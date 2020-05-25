//
// Created by wenghui on 20-3-31.
//

#include "logapi.h"
#include "logapi.h"
#include <iostream>
#include "log.h"
#include "utils.h"
#include "thread.h"
#include "file.h"
#include "time.h"
#include <stdio.h>
#include <fstream>


using namespace LOGCPP_NAMESPACE;

static int ParseLogLevel(int Enable, int szLevel) {
    if (0 == Enable) {
        return LOGLEVEL_NONE;
    } else {
        return szLevel;
    }
}

void logcpp_write(int level, const char *file, int line, const char *func, const char *fmt, ...) {
    va_list args;
    va_start(args, fmt);
    logcpp_write2(level, file, line, func, fmt, args);
    va_end(args);
}


int InitLog(int enable,
            const char *module,
            int level,
            int mode,
            const char *files_path) {

    if (ENABLE_YES != enable && ENABLE_NO != enable) {
        cout << "enable setting error" << endl;
        return -1;
    }
    if (MODE_CONSOLE == module) {
        cout << "module setting error" << endl;
        return -1;
    }

    if (level < LOGLEVEL_TRACE || level > LOGLEVEL_FATAL) {
        cout << "level setting error" << endl;
        return -1;
    }
    if (MODE_CONSOLE != mode && MODE_FILE != mode) {
        cout << "mode setting error" << endl;
        return -1;
    }

    if (MODE_FILE == mode) {
        if (files_path == NULL) {
            cout << "files_path setting error" << endl;
            return -1;
        }

        if (!File::Access(files_path)) {
            if (!Directory::CreateDir(files_path)) {
                cout << "files_path setting error" << endl;
                return -1;
            }
        }
    }

    if (logcpp_init() < 0) {
        return -1;
    }

    logcpp_output_t opts[2];
    memset(opts, 0, sizeof(opts));
    int log_level = LOGLEVEL_WARN, cnt = 0;
    log_level = ParseLogLevel(enable, level);

    bool to_console = true;
    if (to_console) {
        strcpy(opts[cnt].module, module);
        opts[cnt].type = ALOT_STDOUT;
        opts[cnt].level = log_level;
        ++cnt;
    }

    if (ALOT_FILE == mode) {
        strcpy(opts[cnt].module, module);
        opts[cnt].type = ALOT_FILE;
        opts[cnt].level = log_level;
        strcpy(opts[cnt].path, files_path);
        ++cnt;
        Directory::MakeDirPath(files_path);
    }

    logcpp_config(opts, cnt);

    Datetime dt = Datetime::GetLocalTime();

    return 0;
}


void UnInitLog() {

}



