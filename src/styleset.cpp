#include "styleset.h"
#include "ccnotepad.h"
#include <QFile>
#include <QPalette>
#include <QApplication>
#include <QDebug>
#include <Qsci/qscilexerglobal.h>


QColor StyleSet::foldfgColor(0xe9, 0xe9, 0xe9, 100);
QColor StyleSet::foldbgColor(0xff, 0xff, 0xff);
QColor StyleSet::marginsBackgroundColor(0xf0f0f0);
QColor StyleSet::bookmarkBkColor(0xececec);

int StyleSet::m_curStyleId = 0;
int StyleSet::m_uiSkin = UI_SKIN_FOLLOW_SCHEME;


GLOBAL_STYLE_OPS* StyleSet::s_global_style = nullptr;

// Таблица тем оформления — единый источник описания тем (рефакторинг фазы 0+1).
// ВАЖНО: name используется как ключ каталогов <appDir>/themes/<name>/ и
// notepad/userstyle/<name>/, поэтому строки имён менять нельзя.
const ThemeInfo s_themeInfos[MAX_SE] = {
	/* DEFAULT_SE */       { "Default",           ":/qss/mystyle.qss", false, false },
	/* BESPIN */           { "Bespin",            ":/qss/common.qss",  true,  true  },
	/* BLACK_BOARD */      { "Black board",       ":/qss/common.qss",  true,  true  },
	/* BLUE_LIGHT */       { "Blue light",        ":/qss/common.qss",  true,  false },
	/* CHOCO */            { "Choco",             ":/qss/common.qss",  true,  true  },
	/* DANSLE_RUSH_DARK */ { "DansLeRuSH-Dark",   ":/qss/common.qss",  true,  true  },
	/* DEEP_BLACK */       { "Deep Black",        ":/qss/common.qss",  true,  true  },
	/* LAVENDER */         { "lavender",          ":/qss/common.qss",  true,  false },
	/* HOT_FUDGE_SUNDAE */ { "HotFudgeSundae",    ":/qss/common.qss",  true,  true  },
	/* MISTY_ROSE */       { "misty rose",        ":/qss/common.qss",  true,  false },
	/* MONO_INDUSTRIAL */  { "Mono Industrial",   ":/qss/common.qss",  true,  true  },
	/* MONOKAI */          { "Monokai",           ":/qss/common.qss",  true,  true  },
	/* OBSIDIAN */         { "Obsidian",          ":/qss/common.qss",  true,  true  },
	/* PLASTIC_CODE */     { "Plastic Code Wrap", ":/qss/common.qss",  true,  true  },
	/* RUBY_BLUE */        { "Ruby Blue",         ":/qss/common.qss",  true,  true  },
	/* TWILIGHT */         { "Twilight",          ":/qss/common.qss",  true,  true  },
	/* VIBRANT_INK */      { "Vibrant Ink",       ":/qss/common.qss",  true,  true  },
	/* YELLOW_RICE */      { "yellow rice",       ":/qss/common.qss",  true,  false },
};

StyleSet::StyleSet()
{
	init();
}

StyleSet::~StyleSet()
{}

void StyleSet::init()
{
	if (s_global_style == nullptr)
	{
		s_global_style = new GLOBAL_STYLE_OPS();

		s_global_style->default_style.styleId = 32;
		s_global_style->indent_guideline.styleId = 37;
		s_global_style->brace_highight.styleId = 34;
		s_global_style->bad_brace_color.styleId = 35;
		s_global_style->current_line_background_color.styleId = -1;
		s_global_style->select_text_color.styleId = -1;
		s_global_style->caret_colour.styleId = 2069;
		s_global_style->edge_colour.styleId = -1;
		s_global_style->line_number_margin.styleId = 33;
		s_global_style->bookmark_margin.styleId = -1;
		s_global_style->fold.styleId = -1;
		s_global_style->fold_active.styleId = -1;
		s_global_style->fold_margin.styleId = -1;
		s_global_style->white_space_stybol.styleId = -1;
		s_global_style->smart_highlighting.styleId = 29;
		s_global_style->find_mark_style.styleId = 31;
		s_global_style->mark_style_1.styleId = 25;
		s_global_style->mark_style_2.styleId = 24;
		s_global_style->mark_style_3.styleId = 23;
		s_global_style->mark_style_4.styleId = 22;
		s_global_style->mark_style_5.styleId = 21;
		s_global_style->incremental_highlight.styleId = 28;
		s_global_style->tags_match_highlight.styleId = 27;
		s_global_style->tags_attribute.styleId = 26;
		//s_global_style->active_tab_focused.styleId = -1;
		//s_global_style->active_tab_unfocused.styleId = -1;
		//s_global_style->active_tab_text.styleId = -1;
		//s_global_style->inactive_tabs.styleId = -1;
		s_global_style->url_hoverred.styleId = -1;
	}

}

void StyleSet::setSkin(int id)
{
	m_curStyleId = id;
	QsciLexer::setCurThemes(m_curStyleId);
	StyleSet::init();
	loadGolbalStyle();

	applyTheme();
}

// Переопределение скина интерфейса: переприменяет QSS текущей темы,
// не трогая цветовую схему редактора
void StyleSet::setUiSkin(int skin)
{
	if (m_uiSkin == skin)
	{
		return;
	}
	m_uiSkin = skin;
	applyTheme();
}

static void applyLightPalette()
{
	QPalette palette;
	palette.setColor(QPalette::Window, QColor(0xf0, 0xf0, 0xf0));
	palette.setColor(QPalette::Base, QColor(0xff, 0xff, 0xff));
	palette.setColor(QPalette::Button, QColor(0xf0, 0xf0, 0xf0));
	qApp->setPalette(palette);
}

static void applyDarkPalette()
{
	QPalette palette;
	palette.setColor(QPalette::Window, QColor(0x2d, 0x2d, 0x30));
	palette.setColor(QPalette::WindowText, QColor(0xe6, 0xe6, 0xe6));
	palette.setColor(QPalette::Base, QColor(0x25, 0x25, 0x26));
	palette.setColor(QPalette::Text, QColor(0xe6, 0xe6, 0xe6));
	palette.setColor(QPalette::Button, QColor(0x3e, 0x3e, 0x42));
	palette.setColor(QPalette::ButtonText, QColor(0xe6, 0xe6, 0xe6));
	palette.setColor(QPalette::ToolTipBase, QColor(0x2d, 0x2d, 0x30));
	palette.setColor(QPalette::ToolTipText, QColor(0xe6, 0xe6, 0xe6));
	qApp->setPalette(palette);
}

// Применение темы: палитра приложения + QSS. Скин интерфейса (UiSkin)
// переопределяет QSS темы, цвета редактора при этом не меняются.
void StyleSet::applyTheme()
{
	QString qssPath = s_themeInfos[m_curStyleId].qssPath;
	bool useLexerColors = s_themeInfos[m_curStyleId].useLexerColors;
	bool dark = s_themeInfos[m_curStyleId].isDark;

	if (m_uiSkin == UI_SKIN_LIGHT)
	{
		qssPath = ":/qss/mystyle.qss";
		useLexerColors = false;
	}
	else if (m_uiSkin == UI_SKIN_DARK)
	{
		qssPath = ":/qss/dark.qss";
		useLexerColors = false;
		dark = true;
	}

	// Палитра: тёмная только у явно выбранного тёмного скина интерфейса.
	// В режиме «как у схемы» палитра остаётся светлой — иначе нативно
	// рисуемые виджеты (меню, некоторые кнопки) получают тёмный фон
	// с тёмным же текстом (подстановка цветов лексера в QSS ненадёжна).
	if (m_uiSkin == UI_SKIN_DARK)
	{
		applyDarkPalette();
	}
	else
	{
		applyLightPalette();
	}

	if (qssPath.isEmpty())
	{
		return;
	}

	QFile file(qssPath);
	if (!file.open(QIODevice::Text | QIODevice::ReadOnly))
	{
		return;
	}

	QString styleSheet = file.readAll();
	if (useLexerColors)
	{
		// В common.qss цвета текста и фона подставляются из глобального лексера
		styleSheet.replace("#ffffff", s_global_style->default_style.fgColor.name());
		styleSheet.replace("#444444", s_global_style->default_style.bgColor.name());
		if (dark)
		{
			styleSheet.replace("#00CCFF", "#0000ff");
		}
	}
	qApp->setStyleSheet(styleSheet);
}

// Перезагрузка глобального стиля Global
void StyleSet::reloadGolbalStyleFromSetFile()
{
	loadGolbalStyle();
}

void StyleSet::loadGolbalStyle()
{
	QsciLexer* pLexer = ScintillaEditView::createLexer(L_GLOBAL);
	QsciLexerGlobal* pGlobalLexer = dynamic_cast<QsciLexerGlobal*>(pLexer);
	if (pGlobalLexer != nullptr)
	{
		// Берём его цветовые атрибуты и заполняем ими структуру.
		// Далее ScintillaEditView напрямую выставляет эти One_Stype_Info.
		One_Stype_Info* pAddr = &s_global_style->global_style;

		for (int i = 0; i <= URL_HOVERRED; ++i)
		{
			pAddr[i].fgColor = pGlobalLexer->color(i);
			pAddr[i].bgColor = pGlobalLexer->paper(i);
			pAddr[i].font = pGlobalLexer->font(i);
		}
	}
	delete pLexer;
}

QString StyleSet::getCurrentStyle()
{
	return getStyleName(m_curStyleId);
}

// Является ли текущая тема тёмной
bool StyleSet::isCurrentDeepStyle()
{
	return s_themeInfos[m_curStyleId].isDark;
}

QString StyleSet::getStyleName(int styleId)
{
	return s_themeInfos[styleId].name;
}

void StyleSet::setCurrentStyle(int themes)
{
	setSkin(themes);
}

void StyleSet::setGlobalFgColor(int style, QColor color)
{
	One_Stype_Info* pStyle = &StyleSet::s_global_style->global_style;

	if (pStyle[style].fgColor != color)
	{
		pStyle[style].fgColor = color;
	}
}

void StyleSet::setGlobalBgColor(int style, QColor color)
{
	One_Stype_Info* pStyle = &StyleSet::s_global_style->global_style;

	if (pStyle[style].bgColor != color)
	{
		pStyle[style].bgColor = color;
	}
}

void StyleSet::setGlobalFont(int style, QFont font)
{
	One_Stype_Info* pStyle = &StyleSet::s_global_style->global_style;

	if (pStyle[style].font != font)
	{
		pStyle[style].font = font;
	}
}
