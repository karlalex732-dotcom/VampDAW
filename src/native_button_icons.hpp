#pragma once
#include "button_style.hpp"

namespace pluto::ui {
inline ButtonIcon nativeActionIcon(const std::wstring&text){
    auto starts=[&](const wchar_t*en,const wchar_t*ru){return text.rfind(en,0)==0||text.rfind(ru,0)==0;};
    if(starts(L"Save",L"Сохранить"))return ButtonIcon::Save;if(starts(L"Open",L"Открыть"))return ButtonIcon::FolderOpen;
    if(starts(L"Delete",L"Удалить")||starts(L"Remove",L"Убрать"))return ButtonIcon::Trash2;
    if(starts(L"Scan",L"Сканировать")||starts(L"Refresh",L"Обновить")||starts(L"Rescan",L"Пересканировать"))return ButtonIcon::RefreshCw;
    if(starts(L"Close",L"Закрыть"))return ButtonIcon::X;if(starts(L"Add",L"Добавить"))return ButtonIcon::Plus;
    if(starts(L"Export",L"Экспорт"))return ButtonIcon::Upload;if(starts(L"Import",L"Импорт"))return ButtonIcon::Download;
    if(starts(L"Play",L"Прослушать")||starts(L"Preview",L"Предпрослушать"))return ButtonIcon::Play;
    if(starts(L"Stop",L"Стоп"))return ButtonIcon::Square;
    if(starts(L"Connect",L"Подключить"))return ButtonIcon::Plug;
    if(starts(L"Controller",L"Контроллер"))return ButtonIcon::SlidersHorizontal;
    if(starts(L"Aggregate Device",L"Агрегатное устройство"))return ButtonIcon::USB;
    if(starts(L"Cancel",L"Отмена"))return ButtonIcon::X;
    if(starts(L"Settings",L"Настройки"))return ButtonIcon::Settings;
    return ButtonIcon::None;
}
inline std::wstring nativeButtonHelp(const std::wstring&value,bool russian){
    if(value==L"×"||value==L"✕")return russian?L"Закрыть окно":L"Close window";
    if(value==L"+")return russian?L"Добавить":L"Add";if(value==L"−"||value==L"-")return russian?L"Уменьшить":L"Decrease";
    if(value==L"↻")return russian?L"Обновить список":L"Refresh list";return value;
}
}
