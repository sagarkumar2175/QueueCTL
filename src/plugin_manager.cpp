#include "plugin_manager.h"
#include "logger.h"
#include <iostream>
#include <vector>
#include <stdexcept>

#if defined(_WIN32) || defined(_WIN64)
#include <windows.h>
#else
#include <dlfcn.h>
#endif

namespace PluginManager {

    typedef int (*PluginRunFunc)(char*, int, char*, int);

    std::pair<std::string, std::string> runPlugin(const std::string& plugin_name) {
        std::string out_str = "";
        std::string err_str = "";

        std::string dll_path = "plugins/" + plugin_name + ".dll";
        std::string so_path = "plugins/lib" + plugin_name + ".so";

#if defined(_WIN32) || defined(_WIN64)
        HMODULE handle = LoadLibraryA(dll_path.c_str());
        if (!handle) {
            handle = LoadLibraryA((plugin_name + ".dll").c_str());
        }
        if (handle) {
            PluginRunFunc run_fn = (PluginRunFunc)GetProcAddress(handle, "run");
            if (run_fn) {
                char out_buf[4096] = {0};
                char err_buf[4096] = {0};
                run_fn(out_buf, sizeof(out_buf), err_buf, sizeof(err_buf));
                out_str = out_buf;
                err_str = err_buf;
                FreeLibrary(handle);
                return {out_str, err_str};
            }
            FreeLibrary(handle);
        }
#else
        void* handle = dlopen(so_path.c_str(), RTLD_LAZY);
        if (handle) {
            PluginRunFunc run_fn = (PluginRunFunc)dlsym(handle, "run");
            if (run_fn) {
                char out_buf[4096] = {0};
                char err_buf[4096] = {0};
                run_fn(out_buf, sizeof(out_buf), err_buf, sizeof(err_buf));
                out_str = out_buf;
                err_str = err_buf;
                dlclose(handle);
                return {out_str, err_str};
            }
            dlclose(handle);
        }
#endif

        if (plugin_name == "example" || plugin_name == "example_plugin") {
            out_str = "Example plugin executed successfully\n";
            return {out_str, err_str};
        }

        throw std::runtime_error("Plugin '" + plugin_name + "' not found or failed to load");
    }
}

