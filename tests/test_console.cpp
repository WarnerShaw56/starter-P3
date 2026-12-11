#include "console.h"
#include "platform.h"
#include "tiny_test.h"

TEST(the_arrow_keys_match_the_letter_controls) {
    CHECK_EQ(console::action_for(platform::KEY_LEFT), Action::Left);
    CHECK_EQ(console::action_for(platform::KEY_RIGHT), Action::Right);
    CHECK_EQ(console::action_for(platform::KEY_UP), Action::Rotate);
    CHECK_EQ(console::action_for(platform::KEY_DOWN), Action::SoftDrop);
    CHECK_EQ(console::action_for('a'), Action::Left);
    CHECK_EQ(console::action_for('D'), Action::Right);
    CHECK_EQ(console::action_for('w'), Action::Rotate);
    CHECK_EQ(console::action_for('s'), Action::SoftDrop);
}

TEST(only_known_keys_can_pause_drop_restart_or_quit) {
    CHECK_EQ(console::action_for(' '), Action::HardDrop);
    CHECK_EQ(console::action_for('p'), Action::Pause);
    CHECK_EQ(console::action_for('r'), Action::Restart);
    CHECK_EQ(console::action_for('q'), Action::Quit);
    CHECK_EQ(console::action_for(platform::KEY_ESC), Action::Quit);
    CHECK_EQ(console::action_for(platform::KEY_END), Action::Quit);
    CHECK_EQ(console::action_for('?'), Action::None);
    CHECK_EQ(console::action_for(platform::KEY_NONE), Action::None);
}

int main() {
    return tiny_test::run_all();
}
