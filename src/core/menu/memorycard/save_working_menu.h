#pragma interface

namespace gt2k_menu {

inline void SaveWorkingMenu::reportFirstHalf(MemorycardOperation *operation, float value) {
    operation->updateProgress(value * 0.5f);
}

inline void SaveWorkingMenu::reportSecondHalf(MemorycardOperation *operation, float value) {
    operation->updateProgress(value * 0.5f + 0.5f);
}

inline long SaveWorkingMenu::run(MemorycardControl *ctrl) {
    ctrl->resetProgress();
    m_child = new MemorycardLayerMenu(0, 0, reinterpret_cast<PageResources *>(ctrl->screen()->layout),
                                      ctrl->screen()->layers[ctrl->screen()->currentLayer],
                                      "working2", "working2_window");
    reinterpret_cast<MemorycardLayerMenuItem *>(m_child)->setPosition(confirmDialogX, confirmDialogY);
    PageResources *res = reinterpret_cast<PageResources *>(ctrl->screen()->layout);
    Item *working = new Item("working2_text_save", res);
    Item *warning = new Item("working2_text_warning", res);
    ResourceItem *node = res->groupItem("working2_bar_base", "hidden");
    Item *bar = reinterpret_cast<PageResourcesBuilder *>(res)->createFromNode(
        reinterpret_cast<const PmbNamedNode *>(node), reinterpret_cast<int>(m_child->window()), 0);
    attachCardLayerItem(m_child, working);
    attachCardLayerItem(m_child, warning);
    attachCardLayerItem(m_child, bar);
    ctrl->pauseManagers();
    MemorycardFile *file = ctrl->selectedFile();
    int port = ctrl->currentPort();
    MemorycardGT3File *gtFile = dynamic_cast<MemorycardGT3File *>(file);
    if (gtFile && file) {
        if (!m_newFile) {
            gtFile = dynamic_cast<MemorycardGT3File *>(ctrl->sourceFile());
            if (!gtFile)
                return MenuResponse(11, reinterpret_cast<int>(new MemorycardWriteErrorDialog(
                    ctrl, confirmDialogX, confirmDialogY))).value;
            if (mcRefreshSlot(port))
                return MenuResponse(11, reinterpret_cast<int>(new MemorycardWriteErrorDialog(
                    ctrl, confirmDialogX, confirmDialogY))).value;
            if (!deleteDirectory(reinterpret_cast<CardDirectory *>(file), port,
                                 reinterpret_cast<void (*)(float, void *)>(reportFirstHalf), ctrl))
                return MenuResponse(11, reinterpret_cast<int>(new MemorycardWriteErrorDialog(
                    ctrl, confirmDialogX, confirmDialogY))).value;
            file = gtFile;
        }
        *gtFile->metadata() = *ctrl->saveMetadata();
        strcpy(gtFile->comment(), ctrl->commentBuffer());
        if (!static_cast<IconPreviewFile *>(file)->write(port, ctrl->saveData(), ctrl->saveSize(), m_format,
                m_newFile ? MemorycardOperationMenu::reportProgress : reportSecondHalf, ctrl))
            return MenuResponse(11, reinterpret_cast<int>(new MemorycardWriteErrorDialog(
                ctrl, confirmDialogX, confirmDialogY))).value;
    }
    playMenuSe(7);
    working->onScript(0);
    warning->onScript(0);
    attachCardLayerItem(m_child, new Item("working2_text_complete", res));
    setPageMode(4);
    bar->markDead();
    Object *window = m_child->window();
    m_child->addItem(new MemorycardCancelItem(res, window, "working2_m_ok", 5));
    clearMcSlotsView(ctrl->slots());
    MemorycardFileManagerBase *manager = ctrl->currentManager();
    if (manager)
        manager->buildDirectory();
    ctrl->resumeManagers();
    refreshMcSlotsSelection(reinterpret_cast<char *>(ctrl->slots()));
    return MenuResponse(0, 10).value;
}

} // namespace gt2k_menu
