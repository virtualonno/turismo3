#pragma interface

namespace gt2k_menu {

inline long LoadWorkingMenu::run(MemorycardControl *ctrl) {
    ctrl->resetProgress();
    m_child = new ConfirmMenu(ctrl, "working", "working_window", "working_icon_face",
                              confirmDialogX, confirmDialogY, 0);
    PageResources *res = reinterpret_cast<PageResources *>(ctrl->screen()->layout);
    Item *working = new Item("working_text_load", res);
    Item *warning = new Item("working_text_warning", res);
    ResourceItem *node = res->groupItem("working2_bar_base", "hidden");
    Item *bar = reinterpret_cast<PageResourcesBuilder *>(res)->createFromNode(
        reinterpret_cast<const PmbNamedNode *>(node), reinterpret_cast<int>(m_child->window()), 0);
    attachCardLayerItem(m_child, working);
    attachCardLayerItem(m_child, warning);
    attachCardLayerItem(m_child, bar);
    ctrl->pauseManagers();
    MemorycardFile *file = ctrl->selectedFile();
    int operation = ctrl->operation();
    int port = ctrl->currentPort();
    const char *name = 0;
    switch (operation) {
    case 12:
    case 17: name = Serialize::replayDataName; break;
    case 19: name = Serialize::ghostDataName; break;
    case 21: name = Serialize::trackDataName; break;
    case 23: name = "SettingSerialize"; break;
    }
    if (file && name) {
        IconPreviewFile *source = static_cast<IconPreviewFile *>(file);
        void *data;
        if (port == 256) {
            data = source->readDemo(MemorycardOperationMenu::reportProgress, ctrl);
        } else {
            if (mcRefreshSlot(port))
                return MenuResponse(11, reinterpret_cast<int>(new MemorycardReadErrorDialog(
                    ctrl, confirmDialogX, confirmDialogY, 0, 0))).value;
            data = source->read(port, MemorycardOperationMenu::reportProgress, ctrl);
            if (data && mcGetLastReadBytes(port) < 16) {
                pdistd::free(data);
                return MenuResponse(11, reinterpret_cast<int>(new MemorycardReadErrorDialog(
                    ctrl, confirmDialogX, confirmDialogY, 1, 0))).value;
            }
        }
        if (data) {
            Serialize::Base *reader = Serialize::createObject(name);
            if (reader->checkVersion(data, ctrl->destination()) > 1) {
                Serialize::destroyObject(reader);
                pdistd::free(data);
                return MenuResponse(11, reinterpret_cast<int>(new MemorycardReadErrorDialog(
                    ctrl, confirmDialogX, confirmDialogY, 0, 1))).value;
            }
            const void *result = reader->unpack(data, ctrl->destination());
            Serialize::destroyObject(reader);
            pdistd::free(data);
            if (!result)
                return MenuResponse(11, reinterpret_cast<int>(new MemorycardReadErrorDialog(
                    ctrl, confirmDialogX, confirmDialogY, 1, 0))).value;
            MemorycardGT3File *gtFile = dynamic_cast<MemorycardGT3File *>(file);
            MemorycardGT3File::LoadedMetadata *out =
                reinterpret_cast<ControlLoadedMetaView *>(ctrl)->loadedMetadata;
            if (out && gtFile) {
                out->data = *gtFile->metadata();
                out->timestamp = *reinterpret_cast<long *>(
                    reinterpret_cast<char *>(gtFile) + 24);
            }
        } else {
            int damaged = 0;
            int error = mcGetResult(port);
            if (error == 2 || error == 0)
                damaged = 1;
            return MenuResponse(11, reinterpret_cast<int>(new MemorycardReadErrorDialog(
                ctrl, confirmDialogX, confirmDialogY, damaged, 0))).value;
        }
    }
    playMenuSe(7);
    working->onScript(0);
    warning->onScript(0);
    attachCardLayerItem(m_child, new Item("working_text_complete", res));
    ctrl->resumeManagers();
    setPageMode(60);
    m_state = 1;
    return MenuResponse(0, 10).value;
}

} // namespace gt2k_menu
