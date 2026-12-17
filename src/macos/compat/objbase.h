#pragma once
#include "windows.h"
#include <uuid/uuid.h>
inline HRESULT CoCreateGuid(GUID*id){uuid_generate(reinterpret_cast<unsigned char*>(id));return S_OK;}
inline int StringFromGUID2(const GUID&id,wchar_t*out,int count){char text[37]{};uuid_unparse(reinterpret_cast<const unsigned char*>(&id),text);auto wide=plutoWide(std::string("{")+text+"}");if(count<=int(wide.size()))return 0;std::copy(wide.begin(),wide.end(),out);out[wide.size()]=0;return int(wide.size())+1;}
