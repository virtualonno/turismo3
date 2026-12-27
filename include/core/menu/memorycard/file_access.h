#ifndef GT3_CORE_MENU_MEMORYCARD_FILE_ACCESS_H
#define GT3_CORE_MENU_MEMORYCARD_FILE_ACCESS_H

#ifdef __GNUG__
#pragma interface
#endif

namespace gt2k_menu {

inline void MemorycardFile::Entry::setIndex(int value) { index = value; }
inline int MemorycardFile::countRetry() { return m_retries++; }
inline void MemorycardFile::setStatus(int status) { m_status = status; }
inline char *MemorycardGT3File::comment() { return reinterpret_cast<char *>(m_metadata.details + 8); }

} // namespace gt2k_menu

#endif
