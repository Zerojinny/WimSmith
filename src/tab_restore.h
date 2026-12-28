// ============================================================
//  WimSmith - tab_restore.h
//  The restore tab: formats a volume (NTFS) and applies one image of a
//  WIM file to it, after two confirmations, or applies it into an empty
//  folder; then (UEFI / BIOS) bcdboot writes the boot files to the
//  chosen system partition. Before the boot files, DISM can add the
//  drivers of a folder to the restored Windows (the DISM of Windows or
//  the one in the folder of the settings). Not offered: the Windows
//  drive, the drive of WimSmith and the drive of the WIM file.
// ============================================================
#pragma once
#include "app.h"

namespace wimsmith
{
    struct RestoreTab
    {
        RestoreTab(App& app, HWND page);
        void Refresh();                       // the default file and the lists (App::RefreshStatus)
        void FillTargets();
        void ReadImages(bool show);
        void SetWim(const wstring& wim, int image);   // from the info tab / after a backup
        void SetLabel(const wstring& label);
        void SelectTarget(const wstring& path);       // a volume "X:\" (after the disk tab)

        App& app;
        HWND page;
        HWND txtWim, btnWim, btnRead, cboImage, cboTarget, btnTgtFolder, btnTgtRefresh, txtLabel;
        HWND chkUefi, chkBios, chkNoBoot, chkCheck, lblBootLang, cboBootLang, cboSysPart, btnPartRefresh, btnApply;
        HWND chkBcdDelete;                    // the existing BCD of the system partition is deleted first (not saved)
        HWND cboCompact;                      // Compact OS: 0 = off, 1..4 = XPRESS4K / 8K / 16K / LZX
        HWND chkDrivers, txtDrivers, btnDrivers;   // drivers added with DISM after the restore
        int Compact() const;

    private:
        ui::Grid grid;
        std::vector<wl::WimImage> images;     // the items of cboImage
        wstring imagesWim;                    // the file they were read from (full path)
        std::vector<Volume> targets;          // the items of cboTarget
        struct SysItem { bool has = false; DiskPartition part; };
        std::vector<SysItem> sysItems;        // the items of cboSysPart
        std::vector<DiskPartition> partitions;
        bool partsKnown = false, partsLoading = false, bootSync = false;
        wstring bootTargetKey, bootFw;

        void Layout(int w, int h);
        const Volume* Target() const;
        const wl::WimImage* Image() const;
        wstring ImageText(int index) const;
        void LoadPartitions();
        wstring TargetText(const Volume& v) const;   // the volume line + "GPT disk 1" once the partitions are read
        // the WIM file read through a slow link: on the network at 100 Mbit/s
        // or slower, or on a USB device at USB 2.0 or slower while this PC has
        // USB 3.0 ports. A warning (show) or a log line, once per file.
        void CheckSource(const wstring& wim, bool show);
        wstring srcWarned, srcLogged;
        void ShowTargetStyles();
        const DiskPartition* TargetPartition() const;
        void BootBoxChanged(HWND box);
        wstring Firmware() const;
        void UpdateBoot();
        void TargetChanged();
        int DefaultSysPart(const DiskPartition& tp, const wstring& fw) const;
        void AddSysPart(const DiskPartition& p, const DiskPartition& target);
        void ChooseWim();
        void ChooseTargetFolder();
        void SetBusy(bool busy);
        void StartApply();
        void StartApplyToFolder(const wstring& wim, const wl::WimImage& img, const wstring& imgText, const wstring& folder);
        void UpdateDrivers();
        // drivers checked: the folder and dism.exe are checked, the job keys
        // drivers / dism set and a line added to the question; false = refused
        bool DriversJob(Job& job, wstring& question, wstring& folder);
    };
}
