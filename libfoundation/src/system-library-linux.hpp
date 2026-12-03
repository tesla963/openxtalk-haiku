/*                                                                     -*-c++-*-
 Copyright (C) 2017 LiveCode Ltd.
 
 This file is part of LiveCode.
 
 LiveCode is free software; you can redistribute it and/or modify it under
 the terms of the GNU General Public License v3 as published by the Free
 Software Foundation.
 
 LiveCode is distributed in the hope that it will be useful, but WITHOUT ANY
 WARRANTY; without even the implied warranty of MERCHANTABILITY or
 FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License
 for more details.
 
 You should have received a copy of the GNU General Public License
 along with LiveCode.  If not see <http://www.gnu.org/licenses/>.  */

#include "system-private.h"

#include <foundation-auto.h>

/* ================================================================
 * Linux Handle Class
 * ================================================================ */

/* The __MCSLibraryHandleLinux class is a specialization of the POSIX handle
 * implementation. It overrides CreateWithAddress to handle the case where an
 * address in the executable is given, in this case, dladdr does not return
 * a dlopen'able dli_fname, but the link_map does. Additionally, it implements
 * CopyNativePath by using dlinfo and RTLD_DI_LINKMAP. This returns a usable
 * path in all cases *except* when the handle belongs to the executable image.
 * In this case, /proc/self/exe is fetched, resolved and returned as the
 * path of the library.
 */

#include "system-library-posix.hpp"
#if defined(__HAIKU__)
#include <kernel/image.h>
#endif

#include <link.h>
#include <sys/stat.h>
#include <unistd.h>

class __MCSLibraryHandleLinux: public __MCSLibraryHandlePosix
{
public:
#if defined(__HAIKU__)
    ~__MCSLibraryHandleLinux(void)
    {
        if (m_handle == reinterpret_cast<void *>(static_cast<intptr_t>(-2)))
            m_handle = nullptr;
    }

    void *LookupSymbol(MCStringRef p_symbol) const
    {
        if (m_handle == reinterpret_cast<void *>(static_cast<intptr_t>(-2)))
        {
            MCAutoStringRefAsCString t_cstring_symbol;
            if (!t_cstring_symbol.Lock(p_symbol))
                return nullptr;
            return dlsym(RTLD_DEFAULT, *t_cstring_symbol);
        }
        return __MCSLibraryHandlePosix::LookupSymbol(p_symbol);
    }
#endif
    /* This function will not work 100% correctly (for all addresses) until
     * we compile with PIC. */
    bool CreateWithAddress(void *p_address)
    {
        void *t_dl_handle = nullptr;
        
#if defined(__HAIKU__)
        Dl_info t_addr_info;
        if (dladdr(p_address, &t_addr_info) != 0 &&
            t_addr_info.dli_fname != nullptr &&
            *(t_addr_info.dli_fname) != '\0')
        {
            t_dl_handle = dlopen(t_addr_info.dli_fname, RTLD_LAZY);
        }
        if (t_dl_handle == nullptr)
        {
            /* On Haiku, dlopen(NULL, ...) returns RTLD_DEFAULT == (void*)0.
             * Use a non-null sentinel so IsDefined() is true and LookupSymbol()
             * delegates to dlsym(RTLD_DEFAULT, ...). */
            m_handle = reinterpret_cast<void *>(static_cast<intptr_t>(-2));
            return true;
        }
#else
        /* We use dladdr1 to get both the Dl_info and the link map entry. */
        Dl_info t_addr_info;
        struct link_map *t_link_map = nullptr;
        if (dladdr1(p_address,
                   &t_addr_info,
                   (void **)&t_link_map,
                   RTLD_DL_LINKMAP) != 0)
        {
            /* If the link_map has a non-empty l_name, then we can use that to
             * open another handle to the library.
             * Otherwise, if it has a non-empty Dl_info.fli_name then we take it
             * to be in the main executable. */
            if (*(t_link_map->l_name) != '\0')
            {
                t_dl_handle = dlopen(t_link_map->l_name,
                                     RTLD_LAZY);
        
            }
            else if (*(t_addr_info.dli_fname) != '\0')
            {
                t_dl_handle = dlopen(NULL,
                                     RTLD_LAZY);
            }
        }
#endif

        if (t_dl_handle == nullptr)
        {
            /* TODO: Use dlerror */
            return __MCSLibraryThrowCreateWithAddressFailed(p_address);
        }
        
        m_handle = t_dl_handle;
        
        return true;
    }
    
    bool
    CopyNativePath(MCStringRef& r_native_path) const
    {
#if defined(__HAIKU__)
        image_info t_info;
        int32 t_cookie = 0;
        while (get_next_image_info(0, &t_cookie, &t_info) == B_OK)
        {
            if (t_info.type == B_APP_IMAGE)
                return MCStringCreateWithSysString(t_info.name, r_native_path);
        }
        return __MCSLibraryThrowResolvePathFailed();
#else
        struct link_map *t_link_map = nullptr;
        if (dlinfo(m_handle,
                   RTLD_DI_LINKMAP,
                   &t_link_map) != 0)
        {
            return __MCSLibraryThrowResolvePathFailed();
        }

        /* If the link_map is NULL, or the l_name field is NULL or the l_name
         * field is "", then we take it to be the main executable and use a
         * different approach. */
        if (t_link_map == nullptr ||
            t_link_map->l_name == NULL ||
            *(t_link_map->l_name) == '\0')
        {
            char *t_path =
                    realpath("/proc/self/exe",
                             nullptr);
            if (t_path == nullptr)
            {
                return __MCSLibraryThrowResolvePathFailed();
            }
            return MCStringCreateWithSysString(t_path,
                                               r_native_path);
        }
            
        return MCStringCreateWithSysString(t_link_map->l_name, r_native_path);
#endif
    }
};

typedef class __MCSLibraryHandleLinux __MCSLibraryHandle;

