// main.cpp — 入口：创建 QApplication，交给 Bootstrapper 完成两阶段启动。
#include "app/application.h"

#include <QApplication>
#include <QResource>
#include <QTimer>

#include <csignal>

int main(int argc, char **argv)
    {
    std::signal(SIGPIPE, SIG_IGN);

    Q_INIT_RESOURCE(neko);
    Q_INIT_RESOURCE(qss);

    QApplication app(argc, argv);

    try
        {
        return ::app::assembly::runApplication();
        }
    catch (const std::exception &e)
        {
        std::fprintf(stderr, "startup failed: %s\n", e.what());
        return 1;
        }
    catch (...)
        {
        std::fprintf(stderr, "startup failed: unknown exception\n");
        return 1;
        }
    }
