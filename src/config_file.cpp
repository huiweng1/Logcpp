//
// Created by wenghui on 20-3-18.
//

#include "config_file.h"
#include "include/yaml-cpp/yaml.h"
#include <iostream>


Config g_cfgConfig;

#define YAML_GET_VALUE(value, node,type) \
    if(node) { \
        value = node.as<type>(); \
    } \

#define YAML_GET_SUB_OBJECT(value, node, type) \
    if(node) { \
        Load##type(node, value); \
    } \


static void LoadLogConfig(const YAML::Node& node, LogConfig& config) {
    YAML_GET_VALUE(config.enable, node["enable"], std::string);
    YAML_GET_VALUE(config.level,  node["level"],  std::string);
    YAML_GET_VALUE(config.files_path,   node["files_path"],   std::string);
    YAML_GET_VALUE(config.mode,  node["mode"],  std::string);
    YAML_GET_VALUE(config.rotation_size,  node["rotation_size"],  int);
    YAML_GET_VALUE(config.rotation_count,  node["rotation_count"],  int);
    YAML_GET_VALUE(config.compression,  node["compression"],  std::string);
    YAML_GET_VALUE(config.rotation_period,  node["rotation_period"],  std::string);

}

static void LoadConfig(const YAML::Node& node, Config& config) {
    YAML_GET_SUB_OBJECT(config.log,     node["log"],        LogConfig)
}



bool LoadConfig(const char* szFilename) {
    g_cfgConfig = Config();
    try {
        auto config = YAML::LoadFile(szFilename);
        if(!config) {
            return false;
        }

        LoadConfig(config, g_cfgConfig);
    } catch(const std::exception& e) {
        std::cout << e.what() << std::endl;
        return false;
    }

    return true;
}
