#include <iostream>
#include <cstring>

#if defined(_WIN32) || defined(_WIN64)
#define PLUGIN_API __declspec(dllexport)
#else
#define PLUGIN_API __attribute__((visibility("default")))
#endif

extern "C" {
    PLUGIN_API int run(char* out_buf, int out_size, char* err_buf, int err_size) {
        std::string output = "Example plugin executed successfully!";
        if (out_buf && out_size > 0) {
            strncpy(out_buf, output.c_str(), out_size - 1);
            out_buf[out_size - 1] = '\0';
        }
        if (err_buf && err_size > 0) {
            err_buf[0] = '\0';
        }
        return 0;
    }
}

