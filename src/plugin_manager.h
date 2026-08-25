#ifndef PLUGIN_MANAGER_H
#define PLUGIN_MANAGER_H

#include <string>
#include <utility>

namespace PluginManager {
    std::pair<std::string, std::string> runPlugin(const std::string& plugin_name);
}

#endif // PLUGIN_MANAGER_H

