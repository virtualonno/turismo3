#pragma interface

namespace gt2k_menu {

inline long DeleteWorkingMenu::run(MemorycardControl *ctrl) {
    ctrl->resetProgress();
    m_child = new ConfirmMenu(ctrl, "working", "working_window", "working_icon_face",
                              confirmDialogX, confirmDialogY, 0);
    PageResources *res = reinterpret_cast<PageResources *>(ctrl->screen()->layout);
    Item *working = new Item("working_text_delete", res);
    Item *warning = new Item("working_text_warning", res);
    ResourceItem *node = res->groupItem("working_bar_base", "hidden");
    Item *bar = reinterpret_cast<PageResourcesBuilder *>(res)->createFromNode(
        reinterpret_cast<const PmbNamedNode *>(node), reinterpret_cast<int>(m_child->window()), 0);
    attachCardLayerItem(m_child, working);
    attachCardLayerItem(m_child, warning);
    attachCardLayerItem(m_child, bar);
    ctrl->pauseManagers();
    MemorycardFile *file = ctrl->selectedFile();
    int port = ctrl->currentPort();
    if (file && port >= 0) {
        if (mcRefreshSlot(port))
            return MenuResponse(11, reinterpret_cast<int>(new MemorycardWriteErrorDialog(
                ctrl, confirmDialogX, confirmDialogY))).value;
        if (!deleteDirectory(reinterpret_cast<CardDirectory *>(file), port,
                             reinterpret_cast<void (*)(float, void *)>(MemorycardOperationMenu::reportProgress), ctrl))
            return MenuResponse(11, reinterpret_cast<int>(new MemorycardWriteErrorDialog(
                ctrl, confirmDialogX, confirmDialogY))).value;
    }
    playMenuSe(7);
    working->onScript(0);
    warning->onScript(0);
    attachCardLayerItem(m_child, new Item("working_text_complete", res));
    setPageMode(4);
    bar->markDead();
    Object *window = m_child->window();
    m_child->addItem(new MemorycardCancelItem(res, window, "working_m_ok", 7));
    clearMcSlotsView(ctrl->slots());
    MemorycardFileManagerBase *manager = ctrl->currentManager();
    if (manager) {
        // Japan rebuilds the directory after a deletion. Later versions update it in place.
#if !GT3_SAVED_GAME_RESUME
        manager->buildDirectory();
#else
        manager->updateDirectory();
#endif
    }
    refreshMcSlotsSelection(reinterpret_cast<char *>(ctrl->slots()));
    ctrl->resumeManagers();
    return MenuResponse(0, 10).value;
}

} // namespace gt2k_menu
