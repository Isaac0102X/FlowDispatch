#ifndef FLOWDISPATCH_SRC_UI_NEKO_UTILITY_H_
#define FLOWDISPATCH_SRC_UI_NEKO_UTILITY_H_

//#include "3rdparty/base64.h"

#include <random>

#include <QApplication>
#include <QDateTime>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLocale>
#include <QMessageBox>
#include <QRegularExpression>
#include <QTcpServer>
#include <QTimer>
#include <QUrlQuery>
#include <QFileInfo>
#include <QTextDocument>
#include <QTextCursor>

// #ifdef Q_OS_WIN
// #include "sys/windows/guihelper.h"
// #endif

#include <cassert>
#include <utility>

#ifdef QT_DEBUG
#define GFW_ASSERT(expr) assert(expr)
#else
#define GFW_ASSERT(expr) ((void)0)
#endif

#define FIRST_OR_SECOND(a, b) a.isEmpty() ? b : a

inline const QString kUnicodeLro = QString::fromUtf8(QByteArray::fromHex("E280AD"));

#define INT2_STRING(num) QString::number(num)

inline QString subStrBefore(QString str, const QString &sub) {
    if (!str.contains(sub)) return str;
    return str.left(str.indexOf(sub));
    }

inline QString subStrAfter(QString str, const QString &sub) {
    if (!str.contains(sub)) return str;
    return str.right(str.length() - str.indexOf(sub) - sub.length());
    }

QString qStringList2Command(const QStringList &list);

QStringList splitLinesSkipSharp(const QString &string, int max_line = 0);

// Base64

QByteArray decodeB64IfValid(const QString &input, QByteArray::Base64Options options = QByteArray::Base64Option::Base64Encoding);

// URL

class QUrlQuery;

#define GET_QUERY(url) QUrlQuery((url).query(QUrl::ComponentFormattingOption::FullyDecoded));

QString getQueryValue(const QUrlQuery &q, const QString &key, const QString &def = "");

QString getRandomString(int random_string_length);

quint64 getRandomUint64();

// JSON

class QJsonObject;
class QJsonArray;

QJsonObject qString2QJsonObject(const QString &json_string);

QString qJsonObject2QString(const QJsonObject &json_object, bool compact);

template<typename T>
QJsonArray qList2QJsonArray(const QList<T> &list);

QList<int> qJsonArray2QListInt(const QJsonArray &arr);

#define QJSONARRAY_ADD(arr, add) \
for (const auto &a: (add)) { \
        (arr) += a;              \
    }
#define QJSONOBJECT_COPY(src, dst, key) \
if (src.contains(key)) dst[key] = src[key];
#define QJSONOBJECT_COPY2(src, dst, src_key, dst_key) \
if (src.contains(src_key)) dst[dst_key] = src[src_key];

QList<QString> qJsonArray2QListString(const QJsonArray &arr);

namespace
    {
    inline QByteArray readFile(const QString &path)
        {
        QFile file(path);
        GFW_ASSERT(true==file.open(QFile::ReadOnly));
        return file.readAll();
        }

    inline QString readFileText(const QString &path)
        {
        QFile file(path);
        GFW_ASSERT(true==file.open(QFile::ReadOnly | QFile::Text));
        QTextStream stream(&file);
        return stream.readAll();
        }

    // Validators

    inline bool isIpAddress(const QString &str)
        {
        auto address = QHostAddress(str);
        if (address.protocol() == QAbstractSocket::IPv4Protocol ||
            address.protocol() == QAbstractSocket::IPv6Protocol)
            return true;
        return false;
        }

    inline bool isIpAddressV4(const QString &str)
        {
        auto address = QHostAddress(str);
        if (address.protocol() == QAbstractSocket::IPv4Protocol)
            return true;
        return false;
        }

    inline bool isIpAddressV6(const QString &str)
        {
        auto address = QHostAddress(str);
        if (address.protocol() == QAbstractSocket::IPv6Protocol)
            return true;
        return false;
        }

    // [2001:4860:4860::8888] -> 2001:4860:4860::8888
    inline QString unwrapIpV6Host(QString &str) {
        return str.replace("[", "").replace("]", "");
        }

    // [2001:4860:4860::8888] or 2001:4860:4860::8888 -> [2001:4860:4860::8888]
    inline QString wrapIpV6Host(QString &str) {
        if (!isIpAddressV6(str)) return str;
        return "[" + unwrapIpV6Host(str) + "]";
        }

    inline QString displayAddress(QString server_address, int server_port) {
        if (server_address.isEmpty() && server_port == 0) return {};
        return wrapIpV6Host(server_address) + ":" + INT2_STRING(server_port);
        };

    inline bool inRange(unsigned x, unsigned low, unsigned high) {
        return (low <= x && x <= high);
        }

    inline bool isValidPort(int port) {
        return inRange(port, 1, 65535);
        }

    // UI
    inline QWidget *getMessageBoxParent(QWidget *mainwindow = nullptr)
        {
        auto active_window = QApplication::activeWindow();
        if (active_window == nullptr && mainwindow != nullptr)
            {
            if (mainwindow->isVisible())
                return mainwindow;
            return nullptr;
            }
        return active_window;
        }

    template<typename EMITTER, typename SIGNAL, typename RECEIVER, typename ReceiverFunc>
    inline void connectOnce(EMITTER *emitter, SIGNAL signal, RECEIVER *receiver, ReceiverFunc f,
        Qt::ConnectionType connection_type = Qt::AutoConnection) {
        auto connection = std::make_shared<QMetaObject::Connection>();
        auto onTriggered = [connection, f](auto... arguments) {
            std::invoke(f, arguments...);
            QObject::disconnect(*connection);
        };

        *connection = QObject::connect(emitter, signal, receiver, onTriggered, connection_type);
        }

    inline QString findCoreAsset(const QString &name)
        {
        QStringList search{};
        search << QApplication::applicationDirPath();
        search << "/usr/share/sing-geoip";
        search << "/usr/share/sing-geosite";
        search << "/usr/share/sing-box";
        search << "/usr/lib/nekobox";
        search << "/usr/share/nekobox";
        for (const auto &dir : std::as_const(search))
            {
            if (dir.isEmpty())
                continue;
            QFileInfo asset(dir + "/" + name);
            if (asset.exists())
                {
                return asset.absoluteFilePath();
                }
            }
        return {};
        }

    //获取 nekobox_core 的真实路径
    inline QString findNekoCore()
        {
        auto fn = QApplication::applicationDirPath() + "/nekobox_core";
        auto fi = QFileInfo(fn);
        //如果是符号链接则返回实际位置
        if (fi.isSymLink())
            return fi.symLinkTarget();
        return fn;
        }

    // IsAdmin 主要判断：有无权限启动 Tun
    // bool IsAdmin()
    //     {
    //     short isAdminCache = -1;
    //     if (isAdminCache >= 0)
    //         return isAdminCache;

    //     bool admin = false;
    // #ifdef Q_OS_WIN
    //     admin = Windows_IsInAdmin();
    // #else
    // #ifdef Q_OS_LINUX
    //     admin |=
    //         Linux_GetCapString(FindNekoBoxCoreRealPath()).contains("cap_net_admin");
    // #endif
    //     admin |= geteuid() == 0;
    // #endif

    //     isAdminCache = admin;
    //     return admin;
    //     };


    QStringList splitLines(const QString &string)
        {
    #if QT_VERSION >= QT_VERSION_CHECK(5, 14, 0)
        return string.split(QRegularExpression("[\r\n]"),
                             Qt::SplitBehaviorFlags::SkipEmptyParts);
    #else
        return _string.split(QRegularExpression("[\r\n]"), QString::SkipEmptyParts);
    #endif
        }

    inline QStringList splitLinesSkipSharp(const QString &string, int max_line)
        {
        auto lines = splitLines(string);
        QStringList new_lines;
        int i = 0;
        for (const auto &line : std::as_const(lines))
            {
            if (line.trimmed().startsWith("#"))
                continue;
            new_lines << line;
            if (max_line > 0 && ++i >= max_line)
                break;
            }
        return new_lines;
        }

    inline QString qStringList2Command(const QStringList &list)
        {
        QStringList new_list;
        for (auto str : list)
            {
            auto q = "\"" + str.replace("\"", "\\\"") + "\"";
            new_list << q;
            }
        return new_list.join(" ");
        }

    inline QString getQueryValue(const QUrlQuery &q, const QString &key,
                          const QString &def)
        {
        auto a = q.queryItemValue(key);
        if (a.isEmpty())
            {
            return def;
            }
        return a;
        }

    inline QString getRandomString(int random_string_length)
        {
        std::random_device rd;
        std::mt19937 mt(rd());

        const QString possible_characters(
            "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789");

        std::uniform_int_distribution<int> dist(0, possible_characters.length() - 1);

        QString random_string;
        for (int i = 0; i < random_string_length; ++i)
            {
            QChar next_char = possible_characters.at(dist(mt));
            random_string.append(next_char);
            }
        return random_string;
        }

    inline quint64 getRandomUint64()
        {
        std::random_device rd;
        std::mt19937 mt(rd());
        std::uniform_int_distribution<quint64> dist;
        return dist(mt);
        }

    inline int mkPort()
        {
        QTcpServer s;
        s.listen();
        auto port = s.serverPort();
        s.close();
        return port;
        }

    inline QString readableSize(const qint64 &size)
        {
        double size_as_double = size;
        static QStringList measures;
        if (measures.isEmpty())
            measures << "B"
                     << "KiB"
                     << "MiB"
                     << "GiB"
                     << "TiB"
                     << "PiB"
                     << "EiB"
                     << "ZiB"
                     << "YiB";
        QStringListIterator it(measures);
        QString measure(it.next());
        while (size_as_double >= 1024.0 && it.hasNext())
            {
            measure = it.next();
            size_as_double /= 1024.0;
            }
        return QString::fromLatin1("%1 %2")
            .arg(size_as_double, 0, 'f', 2)
            .arg(measure);
        }



    inline QString displayTime(long long time, int format_type)
        {
        QDateTime t;
        t.setMSecsSinceEpoch(time * 1000);
        return QLocale().toString(t, QLocale::FormatType(format_type));
        }

    inline void activateWindow(QWidget *w)
        {
        w->setWindowState(w->windowState() & ~Qt::WindowMinimized);
        w->setVisible(true);
    #ifdef Q_OS_WIN
        Windows_QWidget_SetForegroundWindow(w);
    #endif
        w->raise();
        w->activateWindow();
        }


    inline void setTimeout(const std::function<void()> &callback, QObject *obj,
                    int timeout)
        {
        auto t = new QTimer;
        QObject::connect(t, &QTimer::timeout, obj,
                         [=]
                         {
                             callback();
                             t->deleteLater();
                         });
        t->setSingleShot(true);
        t->setInterval(timeout);
        t->start();
        }

    inline void fastAppendTextDocument(const QString &message, QTextDocument *doc)
        {
        QTextCursor cursor(doc);
        cursor.movePosition(QTextCursor::End);
        cursor.beginEditBlock();
        cursor.insertBlock();
        cursor.insertText(message);
        cursor.endEditBlock();
        }
    }
#endif