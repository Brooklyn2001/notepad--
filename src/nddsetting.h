#pragma once
#include <QSettings>
#include <QVariant>

static QString SKIN_KEY = "skinid";
// Скин интерфейса: 0=как у цветовой схемы, 1=светлый, 2=тёмный
static QString UI_SKIN_KEY = "uiskinid";
static QString LANGS_KEY = "langs";
static QString AUTOWARP_KEY = "warp";
static QString INDENT_KEY = "indent";
static QString SHOWSPACE_KEY = "blank";
static QString MAX_BIG_TEXT = "maxtsize";
static QString SOFT_STATUS = "rstatus";
static QString SOFT_KEY = "rkey";
static QString RESTORE_CLOSE_FILE = "restore"; // восстанавливать файлы, открытые при закрытии
static QString PRO_DIR = "prodir";// путь для файлов конфигурации
//static QString RESTORE_SIZE = "rsize";// сохранять размер окна при закрытии
static QString WIN_POS = "pos";// сохранять размер окна при закрытии
static QString ICON_SIZE = "iconsize";// размер иконок
static QString ZOOMVALUE = "zoom"; // кратность масштаба
static QString VERSION = "version";// текущая версия
static QString FINDRESULTPOS = "findpos";// позиция плавающего окна поиска
static QString FILELISTPOS = "filepos";// позиция плавающего окна списка файлов
static QString FILELISTSHOW = "showfilelist"; // показывать ли окно списка файлов
static QString TOOLBARSHOW = "showbar"; // показывать ли панель инструментов
static QString FINDWINSIZE = "findwinsize";// сохранять размер окна поиска (при масштабе 150% размер стабилен — не приходится править вручную)
static QString SHOWWEBADDR = "showweb";// подсветка веб-адресов, двойной клик открывает страницу
static QString FIND_RESULT_FONT_SIZE = "frfs";// размер шрифта результатов поиска, по умолчанию 14
static QString LAST_ACTION_TAB_INDEX = "lati";// индекс активной вкладки при последнем закрытии

static QString RECENT_OPEN_FILE = "recentopenfile";
static QString LAST_OPEN_DIR = "lastdir";
static QString CLEAR_OPENFILE_ON_CLOSE = "clearopenfile"; // очищать историю файлов при закрытии


// Ключи ниже — для winpos.ini, чтобы один файл не разрастался и не замедлял запуск
static QString BATCH_FIND_REPLACE_POS = "bfpos";// размер окна пакетного поиска/замены

class NddSetting
{
public:
	static bool checkNoExistAdd(QString key, QVariant & value);

	static void init();

	static QString getKeyValueFromSets(QString key);

	static bool updataKeyValueFromSets(QString key, QString  value);

	static QByteArray getKeyByteArrayValue(QString key);

	static void updataKeyByteArrayValue(QString key, QByteArray & value);

	static void addKeyValueToSets(QString  key, QString  value);

	static int getKeyValueFromNumSets(const QString key);

	static bool updataKeyValueFromNumSets(const QString key, int value);

	static void addKeyValueToNumSets(QString key, int value);

	static void close();

	static QByteArray getWinPos(QString key);

	static void updataWinPos(QString key, QByteArray& value);

	static QString getKeyValueFromDelaySets(QString key);

	static bool updataKeyValueFromDelaySets(QString key, QString  value);

	static int getKeyValueFromDelayNumSets(QString key);

	static bool updataKeyValueFromDelayNumSets(QString key, int value);

	static bool isDbExist()
	{
		return s_isExistDb;
	}
private:
	static void nddDelaySetInit();
private:

	static bool s_isExistDb;
	static bool s_isContentChanged;
	static int s_reference;

	static QSettings* s_nddSet;

	// По сути то же, что s_nddSet, но этот файл не читается при запуске — ускоряет старт.
	// После запуска файл подгружается по мере обращений к нему.
	static QSettings* s_nddDelaySet;
};
