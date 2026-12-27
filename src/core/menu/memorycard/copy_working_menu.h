#pragma interface

namespace gt2k_menu {

inline long CopyWorkingMenu::run(MemorycardControl *ctrl) {
    ctrl->resetProgress();
    m_child = new ConfirmMenu(ctrl, "working", "working_window", "working_icon_face",
                              confirmDialogX, confirmDialogY, 0);
    PageResources *res = reinterpret_cast<PageResources *>(ctrl->screen()->layout);
    Item *working = new Item("working_text_copy", res);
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
    int dest = ctrl->otherPort();
    if (file && port >= 0 && dest >= 0) {
        if (mcRefreshSlot(port))
            return MenuResponse(11, reinterpret_cast<int>(new MemorycardReadErrorDialog(
                ctrl, confirmDialogX, confirmDialogY, 0, 0))).value;
        if (mcRefreshSlot(dest))
            return MenuResponse(11, reinterpret_cast<int>(new MemorycardWriteErrorDialog(
                ctrl, confirmDialogX, confirmDialogY))).value;
        if (!copyDirectory(reinterpret_cast<CardDirectory *>(file), port, dest, m_overwrite, m_format,
                           reinterpret_cast<void (*)(float, void *)>(MemorycardOperationMenu::reportProgress), ctrl)) {
            if (mcGetResult(port))
                return MenuResponse(11, reinterpret_cast<int>(new MemorycardReadErrorDialog(
                    ctrl, confirmDialogX, confirmDialogY, 0, 0))).value;
            return MenuResponse(11, reinterpret_cast<int>(new MemorycardWriteErrorDialog(
                ctrl, confirmDialogX, confirmDialogY))).value;
        }
    }
    playMenuSe(7);
    working->onScript(0);
    warning->onScript(0);
    attachCardLayerItem(m_child, new Item("working_text_complete", res));
    setPageMode(4);
    bar->markDead();
    Object *window = m_child->window();
    m_child->addItem(new MemorycardCancelItem(res, window, "working_m_ok", 7));
    MemorycardFileManagerBase *manager = ctrl->otherManager();
    if (manager)
        manager->buildDirectory();
    ctrl->resumeManagers();
    return MenuResponse(0, 10).value;
}

} // namespace gt2k_menu
