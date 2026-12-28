// ============================================================
//  WimSmith - tab_browse.h
//  The browse tab: the files of a WIM / ESD / SWM file, read with
//  wimlib (lib\libwim-15.dll, the same as the other tabs).
//   - wimlib_iterate_dir_tree lists the chosen image in the background;
//     the folders are shown as a tree, the content of a folder as a list.
//   - Extract: wimlib_extract_paths puts the selected files / folders
//     into a hidden work folder in the chosen folder (without ACLs, so no
//     administrator rights), then they are moved up; a cancelled extract
//     leaves nothing in the target.
//   - Open: a file is extracted to %TEMP%\WimSmith_view and opened with
//     its program (a program file: its folder is shown instead).
//   - Edit (the [Edit] button, the right mouse button, Del / F2 / F5, a drop
//     from Explorer): new folder, add files / a folder, rename, delete in the
//     image shown. Each edit is wimlib_update_image on a WIMStruct kept open
//     (`edited`): the listing shows it at once, the file is not written.
//     [Save] writes all of them with one wimlib_overwrite (in place: the new
//     data is appended, the file stays usable when this is cancelled or
//     fails); [Discard] drops them. Added files get no ACLs. Not for a split
//     WIM or a read-only file.
//  Only [Save] writes to the WIM file.
// ============================================================
#pragma once
#include "app.h"
#include <atomic>
#include <memory>

namespace wimsmith
{
    struct BrowseTab
    {
        BrowseTab(App& app, HWND page);
        void SetDefault(const wstring& wim);
        void ShowWim(const wstring& wim, int image);  // from the info tab
        void WimChanged(const wstring& wim);          // the info tab changed it: images read again
        bool Extracting() const { return running && !listing; }
        void Cancel();
        void ShowProgress(HWND target, int pct, const wstring& state);   // from the extracting thread
        // files / folders dropped from Explorer on the list (the folder shown) or a tree folder
        void Dropped(HWND on, POINT pt, const std::vector<wstring>& paths);
        // unsaved edits: false when the user keeps them (asked), true when there are none (now)
        bool DropEdits();
        // edits of this file not saved yet: another tab must not write it meanwhile
        bool HasEditsOf(const wstring& wim) const { return !pending.empty() && EqualsI(FullPath(wimFile), FullPath(wim)); }

        App& app;
        HWND page;

        struct Node;
        struct Row
        {
            wstring Name, Path;               // Path: inside the image ("Windows\notepad.exe")
            long long Size = -1, Time = 0;    // Time: last write, seconds since 1970 (UTC); text only when drawn
            DWORD Attr = 0;
            Node* Dir = nullptr;              // a folder
        };
        struct Node
        {
            wstring Name, Path;               // Path: inside the image ("" = root, "Windows\System32")
            long long Time = 0;
            DWORD Attr = 0;
            Node* Parent = nullptr;
            std::vector<std::unique_ptr<Node>> Dirs;
            std::vector<Row> Files;
            Node* Child(const wstring& name);
        };

    private:
        HWND txtWim, btnBrowse, btnRead, cboImage, btnUp, lblPath;
        HWND tree, splitter, list, btnExtract, btnOpen, btnEdit, btnSave, btnDiscard, bar, btnCancel, lblState;
        ui::Grid grid;
        std::vector<int> images;              // the items of cboImage: the image numbers
        wstring wimFile;                      // the file of the tree shown
        int wimImage = 1;                     // its image
        std::shared_ptr<Node> top;
        Node* current = nullptr;
        std::vector<Row> rows;
        int sortColumn = 0, splitX = -1;
        bool sortDown = false, listing = false, running = false, dragging = false;
        std::shared_ptr<std::atomic<bool>> abort;   // the running listing / extraction stops
        wstring notWritable;                  // why the WIM file shown cannot be changed ("" = it can)
        wstring reopenPath;                   // the folder to show again after an edit
        wstring doneText;                     // the state after the listing that follows an edit
        typedef wl::UpdateCommand UpdateCmd;
        bool needsAdmin = false;              // the file shown can be changed only with administrator rights
        bool appBusy = false;                 // a job of the helper runs (here: an elevated edit)

        void Layout(int w, int h);
        void UpdateButtons();
        void SetState(const wstring& text) { ui::SetText(lblState, text); ui::Relayout(page); }
        void ChooseWim();
        void OpenWim(bool show);
        void ListImage();
        void ListDone(std::shared_ptr<Node> root, int count, int rc, const wstring& err, const wstring& wim, int image,
            ULONGLONG took, const wstring& why, bool admin);
        Node* FindNode(const wstring& path) const;
        // ---- edit ----
        void ShowMenu(POINT pt, Node* folder);        // folder: from the tree (else the list selection)
        bool CanEdit();
        void NewFolder(Node* folder);
        void AddFiles(Node* folder);
        void AddFolder(Node* folder);
        void AddPaths(Node* folder, const std::vector<wstring>& paths);   // files / folders of the PC into folder
        void Rename(const Row& r, Node* parent);
        void Delete(const std::vector<Row>& items);
        // one edit on `edited` (opened with the first one); cleanup: a temporary folder, removed after save / discard
        void RunUpdate(const std::vector<UpdateCmd>& cmds, const wstring& what, const wstring& cleanup);
        void SaveEdits();                     // [Save]: wimlib_overwrite, or the helper replays `pending`
        void SaveElevated(const wstring& what);
        void Saved(const wstring& what, ULONGLONG took);
        void DiscardEdits();                  // [Discard]
        void ClearEdits();
        void UpdateDone(int rc, const wstring& err, const wstring& what, ULONGLONG took);

        // the unsaved edits
        std::shared_ptr<wl::Wim> edited;      // the WIM file shown, changed in memory
        ULONGLONG editedStamp = 0;            // its write time when opened: another program changed it -> no save
        std::vector<UpdateCmd> pending;       // the commands of all edits (for the helper)
        std::vector<wstring> pendingWhat;     // one line per edit (log, count)
        std::vector<wstring> pendingTemp;     // the empty folders of New folder
        HTREEITEM AddTreeItem(HTREEITEM parent, Node* n);
        void FillTreeItem(HTREEITEM item);
        HTREEITEM FindTreeItem(Node* n);
        void ShowFolder(Node* n, bool syncTree);
        std::vector<Row> SelectedRows() const;
        int IconFor(const wstring& name, bool dir);
        void RunExtract(const std::vector<wstring>& paths, const wstring& target, const wstring& state,
            std::function<void(int, const wstring&)> done);
        void ExtractSelected();
        void OpenSelected(bool editor = false);   // editor: the system's default text editor

        // files opened with Edit: saved in the editor -> put back into their image
        struct Watch { wstring file, path, wim; int image = 1; ULONGLONG stamp = 0, seen = 0; };
        std::vector<Watch> watches;
        void WatchSaves();                    // the 1 s timer while there are watches
        size_t shownEdits = 0;                // the number on [Save] and the tab
    };
}
