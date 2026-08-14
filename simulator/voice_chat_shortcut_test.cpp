#include <cassert>

#include "VoiceChatShortcut.h"

int main() {
  const auto pressed = voice_chat_shortcut::report(true);
  assert(pressed.size() == 8);
  assert(pressed[0] == 0x0D);
  assert(pressed[1] == 0x00);
  assert(pressed[2] == 0x19);
  for (std::size_t index = 3; index < pressed.size(); ++index) {
    assert(pressed[index] == 0x00);
  }

  const auto released = voice_chat_shortcut::report(false);
  for (const auto value : released) {
    assert(value == 0x00);
  }
}
