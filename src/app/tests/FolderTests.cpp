// The folder row of the Games tab: a system whose games are sorted into folders gets a row of them above the games.

#include "app/GamesTab.h"
#include "app/tests/Generic.h"
#include "app/tests/Test.h"

namespace tt {
namespace {

struct FolderScene {
    Rig rig;
    GamesTab tab;
    const SystemId system = "sample-c";   // 120 games: 30 in each of the 3 folders, 30 in none
    explicit FolderScene(int folders = 3) : tab(rig.services) {
        rig.library.setFolders(folders);
        tab.openSystem(system);
        tab.onShow();
    }
    void key(Event e) { tab.handle(e); tab.update(0.0f); }
    int games() { return rig.library.gameCount(system); }
    std::string folder() const { return rig.library.gameFolder(); }
    bool onFolders() const { return !tab.hints().empty() && tab.hints()[0].action.str() == "Change folder"; }
};

TEST(folder_row_sits_between_the_search_field_and_the_games) {
    FolderScene s;
    CHECK_EQ(s.games(), 120);
    CHECK(!s.onFolders());        // the tab opens on the games
    s.key(Event::Up);
    CHECK(s.onFolders());
    s.key(Event::Up);
    CHECK(!s.onFolders());        // the search field
    s.key(Event::Down);
    CHECK(s.onFolders());
    s.key(Event::Down);
    CHECK(!s.onFolders());
}

TEST(folder_row_changes_the_list_at_once_and_goes_round) {
    FolderScene s;
    s.key(Event::Up);
    s.key(Event::Right);          // Main: the games in no folder
    CHECK_EQ(s.folder(), std::string("3"));
    CHECK_EQ(s.games(), 30);
    CHECK(s.onFolders());
    s.key(Event::Left);
    CHECK_EQ(s.games(), 120);
    s.key(Event::Left);           // from All to the last folder
    CHECK_EQ(s.folder(), std::string("2"));
    CHECK_EQ(s.games(), 30);
}

TEST(folder_narrows_only_its_system_and_only_while_the_tab_is_shown) {
    FolderScene s;
    const int all = s.rig.library.gameCount(SystemId()), other = s.rig.library.gameCount("sample-b");
    s.key(Event::Up);
    s.key(Event::Right);
    CHECK_EQ(s.rig.library.gameCount(SystemId()), all);
    CHECK_EQ(s.rig.library.gameCount("sample-b"), other);
    s.tab.onHide();
    CHECK_EQ(s.games(), 120);
    s.tab.onShow();
    CHECK_EQ(s.games(), 30);
}

TEST(folder_is_remembered_for_each_system) {
    FolderScene s;
    s.key(Event::Up);
    s.key(Event::Right);
    s.key(Event::Right);
    s.tab.openSystem("sample-b");
    CHECK_EQ(s.folder(), std::string());
    s.tab.openSystem(s.system);
    CHECK_EQ(s.folder(), std::string("0"));
    CHECK_EQ(s.games(), 30);
}

TEST(folder_remembered_survives_a_list_that_comes_late) {
    FolderScene s(0);
    s.rig.library.rememberFolder(s.system, "2");
    s.rig.library.setFolders(3);
    s.tab.update(0.0f);
    CHECK_EQ(s.folder(), std::string("2"));
}

TEST(folder_list_opens_with_a_and_chooses) {
    FolderScene s(12);
    s.key(Event::Up);
    s.key(Event::Confirm);
    CHECK(s.tab.locked());
    s.key(Event::Down);
    s.key(Event::Down);
    s.key(Event::Back);           // closed without a change
    CHECK(!s.tab.locked());
    CHECK_EQ(s.folder(), std::string());
    s.key(Event::Confirm);
    s.key(Event::Down);
    s.key(Event::Down);
    s.key(Event::Confirm);
    CHECK(!s.tab.locked());
    CHECK_EQ(s.folder(), std::string("0"));
}

TEST(folders_are_shown_or_hidden_with_x_on_the_row) {
    FolderScene s;
    s.key(Event::X);
    CHECK(!s.tab.locked());       // only on the row
    s.key(Event::Up);
    s.key(Event::Right);
    s.key(Event::Right);          // Action
    CHECK_EQ(s.folder(), std::string("0"));
    s.key(Event::X);
    CHECK(s.tab.locked());
    s.key(Event::Confirm);        // the cursor is on the folder that is shown: hidden, so all games again
    CHECK(s.tab.locked());        // the list stays open
    CHECK_EQ(s.folder(), std::string());
    CHECK_EQ(s.games(), 120);     // its games are still there
    CHECK_EQ(s.rig.library.rememberedFolder(s.system), std::string());
    s.key(Event::Back);
    CHECK(!s.tab.locked());
    s.key(Event::Right);
    s.key(Event::Right);          // Main, then Puzzle: Action is skipped
    CHECK_EQ(s.folder(), std::string("1"));
    s.key(Event::X);
    s.key(Event::Up);
    s.key(Event::Confirm);        // Action back: the folder that is shown stays
    s.key(Event::Back);
    CHECK_EQ(s.folder(), std::string("1"));
    s.key(Event::Left);
    CHECK_EQ(s.folder(), std::string("0"));
}

TEST(folder_row_stays_when_every_folder_is_hidden) {
    FolderScene s;
    s.key(Event::Up);
    s.key(Event::X);
    for (int i = 0; i < 4; ++i) { s.key(Event::Confirm); s.key(Event::Down); }
    s.key(Event::Back);
    CHECK(s.onFolders());         // so that X can bring them back
    s.key(Event::Right);
    CHECK_EQ(s.folder(), std::string());
    CHECK_EQ(s.games(), 120);
    s.tab.openSystem("sample-b");   // the cursor is on its games
    s.key(Event::Up);
    s.key(Event::Right);
    CHECK(!s.folder().empty());   // hidden for that one system only
}

TEST(no_folder_row_without_folders_or_for_all_games) {
    FolderScene none(0);
    none.key(Event::Up);
    CHECK(!none.onFolders());
    FolderScene s;
    s.tab.openSystem(SystemId());
    s.key(Event::Up);
    CHECK(!s.onFolders());
}

// 120 games: 30 in each of Action (Platform, Racing), Puzzle (the same) and Role-playing (none), 30 in none.
struct SubfolderScene : FolderScene {
    SubfolderScene() { rig.library.setFolders(3, 2); tab.openSystem("sample-b"); tab.openSystem(system); key(Event::Up); }
    std::string walk(Event e, int steps) {
        std::string out;
        while (steps-- > 0) { key(e); out += folder() + " "; }
        return out;
    }
};

TEST(subfolders_are_in_the_row_only_while_their_folder_is_open) {
    SubfolderScene s;
    CHECK_EQ(s.walk(Event::Right, 9), std::string("3 0 0/0 0/1 1 1/0 1/1 2  "));   // into each folder and out of it, then All
    CHECK_EQ(s.walk(Event::Left, 5), std::string("2 1 0 3  "));                    // back: from folder to folder
    s.walk(Event::Right, 2);
    CHECK_EQ(s.games(), 30);      // a folder has the games of its subfolders
    s.key(Event::Right);
    CHECK_EQ(s.games(), 10);
    CHECK_EQ(s.walk(Event::Left, 1), std::string("0 "));
}

TEST(subfolder_is_remembered) {
    SubfolderScene s;
    s.walk(Event::Right, 4);
    s.tab.openSystem("sample-b");
    s.tab.openSystem(s.system);
    CHECK_EQ(s.folder(), std::string("0/1"));
}

TEST(subfolder_is_chosen_in_the_list_of_all_folders) {
    SubfolderScene s;
    s.key(Event::Confirm);
    for (int i = 0; i < 7; ++i) s.key(Event::Down);   // Main, Action and its two, Puzzle and its two
    s.key(Event::Confirm);
    CHECK_EQ(s.folder(), std::string("1/1"));
    s.key(Event::Confirm);
    s.key(Event::LetterPrev);     // from folder to folder, past the subfolders
    s.key(Event::Confirm);
    CHECK_EQ(s.folder(), std::string("0"));
}

TEST(subfolder_hidden_goes_to_its_folder_and_a_hidden_folder_takes_them_along) {
    SubfolderScene s;
    s.walk(Event::Right, 3);
    s.key(Event::X);
    s.key(Event::Confirm);        // Platform
    CHECK_EQ(s.folder(), std::string("0"));
    s.key(Event::Up);
    s.key(Event::Confirm);        // Action
    CHECK_EQ(s.folder(), std::string());
    s.key(Event::Down);           // the next row is Puzzle: the subfolders of Action are folded away
    s.key(Event::Confirm);
    s.key(Event::Back);
    CHECK_EQ(s.walk(Event::Right, 3), std::string("3 2  "));
    s.key(Event::X);
    s.key(Event::Down);
    s.key(Event::Confirm);        // Action back: Platform is still hidden, Racing is not
    s.key(Event::Back);
    CHECK_EQ(s.walk(Event::Right, 4), std::string("3 0 0/1 2 "));
}

}  // namespace
}  // namespace tt
