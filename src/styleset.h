#pragma once
#include <QColor>
#include <QFont>

enum StyleId {
	DEFAULT_SE=0,
	BESPIN,
	BLACK_BOARD,
	BLUE_LIGHT,
	CHOCO,
	DANSLE_RUSH_DARK,
	DEEP_BLACK,
	LAVENDER,
	HOT_FUDGE_SUNDAE,
	MISTY_ROSE,
	MONO_INDUSTRIAL,
	MONOKAI,
	OBSIDIAN,
	PLASTIC_CODE,
	RUBY_BLUE,
	TWILIGHT,
	VIBRANT_INK,
	YELLOW_RICE,
	MAX_SE,
};

#define BLACK_SE DEEP_BLACK

// Скин интерфейса приложения — независим от цветовой схемы редактора
enum UiSkin {
	UI_SKIN_FOLLOW_SCHEME = 0, // как у цветовой схемы (поведение до рефакторинга)
	UI_SKIN_LIGHT,             // светлый
	UI_SKIN_DARK,              // тёмный
};

// Декларативное описание темы оформления: единый источник вместо switch/case.
// ВАЖНО: name — это не просто подпись, а ключ пути: используется для каталогов
// <appDir>/themes/<name>/ и notepad/userstyle/<name>/ (см. qtlangset.cpp).
struct ThemeInfo
{
	const char* name;      // отображаемое имя темы / ключ каталога темы
	const char* qssPath;   // путь к QSS-ресурсу (nullptr — стиль не применяется)
	bool useLexerColors;   // подставлять цвета глобального лексера в QSS-заполнители
	bool isDark;           // тёмная тема
};

extern const ThemeInfo s_themeInfos[MAX_SE];

struct One_Stype_Info {
	int styleId;
	QColor fgColor;
	QColor bgColor;
	QFont font; // Этот font несёт двойной смысл: 1) шрифт, 2) размер шрифта. У некоторых атрибутов (например, размер скобок) нет шрифта, но есть размер — он передаётся через размер шрифта
	One_Stype_Info() :styleId(-1)
	{
	}
	One_Stype_Info(int id, QColor fg, QColor bg) :styleId(id), fgColor(fg), bgColor(bg)
	{
	}
};


// Текущие глобальные атрибуты стиля: любое изменение стиля сначала правит эту структуру,
// остальные места затем синхронизируются по ней
struct GLOBAL_STYLE_OPS {
	One_Stype_Info global_style;
	One_Stype_Info default_style;
	One_Stype_Info indent_guideline;
	One_Stype_Info brace_highight;
	One_Stype_Info bad_brace_color;
	One_Stype_Info current_line_background_color;
	One_Stype_Info select_text_color;
	One_Stype_Info caret_colour;
	One_Stype_Info edge_colour;
	One_Stype_Info line_number_margin;
	One_Stype_Info bookmark_margin;
	One_Stype_Info fold;
	One_Stype_Info fold_active;
	One_Stype_Info fold_margin;
	One_Stype_Info white_space_stybol;
	One_Stype_Info smart_highlighting;
	One_Stype_Info find_mark_style;
	One_Stype_Info mark_style_1;
	One_Stype_Info mark_style_2;
	One_Stype_Info mark_style_3;
	One_Stype_Info mark_style_4;
	One_Stype_Info mark_style_5;
	One_Stype_Info incremental_highlight;
	One_Stype_Info tags_match_highlight;
	One_Stype_Info tags_attribute;
	//One_Stype_Info active_tab_focused;
	//One_Stype_Info active_tab_unfocused;
	//One_Stype_Info active_tab_text;
	//One_Stype_Info inactive_tabs;
	One_Stype_Info url_hoverred;
};

class StyleSet 
{
public:
	StyleSet();
	~StyleSet();

	static void init();
	static void loadGolbalStyle();
	static void reloadGolbalStyleFromSetFile();
	static void setSkin(int id);
	static void setCurrentStyle(int themes);
	// Переопределение скина интерфейса (UiSkin); переприменяет текущую тему
	static void setUiSkin(int skin);
	static int getUiSkin()
	{
		return m_uiSkin;
	}
	static QString getCurrentStyle();
	static StyleId getCurrentSytleId()
	{
		return StyleId(m_curStyleId);
	}
	static bool isCurrentDeepStyle();

	static QString getStyleName(int styleId);
	static QColor foldfgColor;
	static QColor foldbgColor;
	static QColor marginsBackgroundColor;
	static QColor bookmarkBkColor;
	static int m_curStyleId;
	static int m_uiSkin;

	static void applyTheme();

	static void setGlobalFgColor(int style, QColor color);
	static void setGlobalBgColor(int style, QColor color);
	static void setGlobalFont(int style, QFont font);

	static GLOBAL_STYLE_OPS* s_global_style;
};
