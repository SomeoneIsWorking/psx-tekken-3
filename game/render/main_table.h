// The game's main ordering table: what a clear drops, and its order at the end of a frame.
#pragma once

class Core;

namespace tekken3::render {

class MainTable final {
public:
  static void installOverrides(Core &core);

private:
  static void clearOverride(Core *core);
  static void finishOverride(Core *core);
};

} // namespace tekken3::render
