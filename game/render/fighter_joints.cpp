#include "render/fighter_joints.h"

#include "core.h"
#include "gte.h"
#include "native_dispatch.h"

#include <array>
#include <cstdint>
#include <optional>

namespace tekken3::render {
namespace {

// FUN_80036CAC(geometry, packets, ordering table, lit).
constexpr std::uint32_t kDrawPart = 0x80036CACu;
constexpr std::uint32_t kPartVertices = 0u; // offsets in the geometry
constexpr std::uint32_t kPartFaces = 12u;

// Vertex n, counted from 1, as the part's streams name it by the byte 2n: the part's own screen words lie in the
// scratchpad, those it shares with the parts drawn before and after it in main RAM.
constexpr std::uint32_t kOwnWords = 0x1F800000u;
constexpr std::uint32_t kSharedWords = 0x8009BD50u;
constexpr std::uint32_t kVertexCount = 128u;
constexpr std::uint32_t kPointBytes = 8u;
constexpr std::uint32_t kOwnCount = 110u; // up to the depths at 0x1F8001B8

// The stages after the projection, each over the vertices that follow the last stage's.
enum Stage : std::uint32_t {
  AddSharedAndPublish, // half a vertex or a whole one, plus the shared one; both keep the sum
  AddShared,
  AddOwn,
  PublishShared,
  PublishOwn,
  Halve,
  StageCount,
};
constexpr std::uint32_t kHalfEntry = 0x100u;
constexpr std::uint32_t kEntryBits = 9u;
constexpr std::uint32_t kHalveBits = 2u;
constexpr std::uint32_t kKeepsWhole = 1u;

struct FaceShape {
  std::uint32_t corners;
  std::uint32_t faceBytes;
  std::uint32_t packetBytes;
  std::uint32_t cornerBytes;
};
constexpr std::array<FaceShape, 4> kFaceShapes{{{3, 8, 32, 8}, {4, 8, 40, 8}, {3, 8, 40, 12}, {4, 12, 52, 12}}};
constexpr std::uint32_t kFirstCorner = 8u;

// A screen vertex as the stages add and halve it: every field is linear in its projections, the depth as 1/z. A half
// vertex kept for a later part is noted with twice its depth, so its inverse is half too.
class JointPlace {
public:
  JointPlace() = default;
  explicit JointPlace(const GtePlace &place)
      : place_(place), inverse_(place.z > 0.0f ? 1.0f / place.z : 0.0f), known_(true), deep_(place.z > 0.0f) {}

  void halve() {
    scale(0.5f);
  }
  void add(const JointPlace &other) {
    known_ = known_ && other.known_;
    deep_ = deep_ && other.deep_;
    inverse_ += other.inverse_;
    place_.x += other.place_.x;
    place_.y += other.place_.y;
    place_.focal += other.place_.focal;
    place_.centreX += other.place_.centreX;
    place_.centreY += other.place_.centreY;
  }
  [[nodiscard]] bool known() const {
    return known_;
  }
  [[nodiscard]] GtePlace place() const {
    GtePlace place = place_;
    place.z = deep_ ? 1.0f / inverse_ : 0.0f;
    return place;
  }

private:
  void scale(float by) {
    inverse_ *= by;
    place_.x *= by;
    place_.y *= by;
    place_.focal *= by;
    place_.centreX *= by;
    place_.centreY *= by;
  }

  GtePlace place_{};
  float inverse_ = 0.0f;
  bool known_ = false;
  bool deep_ = false;
};

struct Vertex {
  JointPlace place;
  std::uint32_t point = 0; // where the part's own vertex lies, projected only when a stage asks for it
  bool written = false;    // by this part, so memory still holds the word of an earlier one
  bool joint = false;      // the stages wrote it, so the guest left it no place
};
using Vertices = std::array<Vertex, kVertexCount>;

class WordStream {
public:
  WordStream(Core &core, std::uint32_t address) : core_(core), address_(address) {}
  [[nodiscard]] std::uint32_t address() const {
    return address_;
  }
  void skip(std::uint32_t bytes) {
    address_ += bytes;
  }
  std::uint32_t next() {
    const std::uint32_t word = core_.mem_r32(address_);
    address_ += 4u;
    return word;
  }

private:
  Core &core_;
  std::uint32_t address_;
};

// The entries of one list, several to a word, a word ending where nothing is left of it.
template <typename Visit> void forEachEntry(WordStream &stream, std::uint32_t bits, Visit visit) {
  std::uint32_t packed = 0;
  for (std::uint32_t count = stream.next(); count != 0; --count) {
    if (packed == 0) {
      packed = stream.next();
    }
    visit(packed);
    packed >>= bits;
  }
}

std::uint32_t vertexNamed(std::uint32_t entry) {
  return ((entry & 0xFFu) >> 1u) - 1u;
}

JointPlace placeAt(Core &core, std::uint32_t address) {
  const std::optional<psx::cpu::NotedPlace> noted = core.vertexPlaces.at(address, core.mem_r32(address));
  return noted ? JointPlace(noted->place) : JointPlace();
}

// The part's first half over places: what it takes from other parts, its projections, and the stages.
class PartPlaces {
public:
  PartPlaces(Core &core, std::uint32_t geometry) : core_(core) {
    WordStream stream(core, core.mem_r32(geometry + kPartVertices));
    const std::uint32_t firstJoint = vertexNamed(stream.next());
    std::uint32_t at = 0;
    forEachEntry(stream, 8u, [&](std::uint32_t entry) {
      take(at++, placeOf(own_, kOwnWords, entry));
    });
    forEachEntry(stream, 8u, [&](std::uint32_t entry) {
      take(at++, placeOf(shared_, kSharedWords, entry));
    });
    const std::uint32_t count = stream.next();
    if (count == 0) {
      return; // the guest draws nothing then
    }
    for (std::uint32_t point = 0; point < count; ++point, ++at) {
      own(at) = {.point = stream.address(), .written = true};
      stream.skip(kPointBytes);
    }
    const GteRawState held = core.gte().saveRaw();
    at = firstJoint;
    for (std::uint32_t stage = 0; stage < StageCount; ++stage) {
      forEachEntry(stream, stage == Halve ? kHalveBits : kEntryBits, [&](std::uint32_t entry) {
        runStage(static_cast<Stage>(stage), entry, own(at++));
      });
    }
    core.gte().restoreRaw(held);
    drawn_ = true;
  }

  // After the guest's body: the words it computed get their places, in both tables and in the packets.
  void note(std::uint32_t geometry, std::uint32_t packets) {
    if (!drawn_) {
      return;
    }
    noteTable(own_, kOwnWords);
    noteTable(shared_, kSharedWords);
    std::uint32_t face = core_.mem_r32(geometry + kPartFaces);
    for (const FaceShape &shape : kFaceShapes) {
      std::uint32_t count = core_.mem_r32(face);
      face += 4u;
      for (; count != 0; --count, face += shape.faceBytes, packets += shape.packetBytes) {
        const std::uint32_t corners = core_.mem_r32(face);
        for (std::uint32_t corner = 0; corner < shape.corners; ++corner) {
          const std::uint32_t vertex = corner == 3u ? corners >> 25u : (corners >> (corner * 7u + 2u)) & 0x7Fu;
          noteWord(
              own(vertex), core_.mem_r32(kOwnWords + vertex * 4u), packets + kFirstCorner + corner * shape.cornerBytes);
        }
      }
    }
  }

private:
  Vertex &own(std::uint32_t vertex) {
    return own_[vertex % kVertexCount];
  }
  void take(std::uint32_t vertex, const JointPlace &place) {
    own(vertex) = {.place = place, .written = true};
  }
  void resolve(Vertex &vertex) {
    if (vertex.point == 0) {
      return;
    }
    const std::uint32_t xy = core_.mem_r32(vertex.point);
    const std::uint32_t z = core_.mem_r32(vertex.point + 4u);
    vertex.point = 0;
    vertex.place = JointPlace(core_.gte()
                                  .projectCorner({static_cast<std::int16_t>(xy & 0xFFFFu),
                                                  static_cast<std::int16_t>(xy >> 16u),
                                                  static_cast<std::int16_t>(z & 0xFFFFu)})
                                  .vertex.place());
  }
  JointPlace placeOf(Vertices &table, std::uint32_t words, std::uint32_t entry) {
    const std::uint32_t index = vertexNamed(entry) % kVertexCount;
    Vertex &vertex = table[index];
    resolve(vertex);
    return vertex.written ? vertex.place : placeAt(core_, words + index * 4u);
  }
  void publish(Vertices &table, std::uint32_t entry, const Vertex &vertex) {
    table[vertexNamed(entry) % kVertexCount] = vertex;
  }
  void runStage(Stage stage, std::uint32_t entry, Vertex &vertex) {
    resolve(vertex);
    vertex.written = true;
    vertex.joint = true;
    if (stage == Halve) {
      if ((entry & 3u) != kKeepsWhole) {
        vertex.place.halve();
      }
      return;
    }
    if ((entry & kHalfEntry) != 0) {
      vertex.place.halve();
    }
    switch (stage) {
    case AddSharedAndPublish:
      vertex.place.add(placeOf(shared_, kSharedWords, entry));
      publish(shared_, entry, vertex);
      break;
    case AddShared:
      vertex.place.add(placeOf(shared_, kSharedWords, entry));
      break;
    case AddOwn:
      vertex.place.add(placeOf(own_, kOwnWords, entry));
      break;
    case PublishShared:
      publish(shared_, entry, vertex);
      break;
    default:
      publish(own_, entry, vertex);
      break;
    }
  }
  void noteTable(const Vertices &table, std::uint32_t words) {
    for (std::uint32_t vertex = 0; vertex < (words == kOwnWords ? kOwnCount : kVertexCount); ++vertex) {
      noteWord(table[vertex], core_.mem_r32(words + vertex * 4u), words + vertex * 4u);
    }
  }
  // A packet of a face the guest turned away still holds an older word, which keeps its own place.
  void noteWord(const Vertex &vertex, std::uint32_t word, std::uint32_t address) {
    if (vertex.joint && vertex.place.known() && core_.mem_r32(address) == word) {
      core_.vertexPlaces.note(address, word, {.place = vertex.place.place(), .site = kDrawPart});
    }
  }

  Core &core_;
  bool drawn_ = false;
  Vertices own_{};
  Vertices shared_{};
};

} // namespace

void FighterJoints::installOverrides(Core &core) {
  psx::cpu::installNativeOverride(core, kDrawPart, "Tekken3::fighterPart", drawPartOverride);
}

void FighterJoints::drawPartOverride(Core *core) {
  const std::uint32_t geometry = core->r[4];
  const std::uint32_t packets = core->r[5];
  std::optional<PartPlaces> places;
  if (core->vertexPlaces.tracking() && core->mem_r32(geometry + kPartVertices) != 0) {
    places.emplace(*core, geometry);
  }
  psx::cpu::callOriginalToReturn(
      *core, kDrawPart, psx::cpu::ExecutionBudget::currentTurn(*core), "Tekken3::fighterPart original");
  if (places) {
    places->note(geometry, packets);
  }
}

} // namespace tekken3::render
