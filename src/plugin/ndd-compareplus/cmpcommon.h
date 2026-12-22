// Общие определения маркеров ComparePlus для редактора NDD и для окна «две панели».
#pragma once

#include <qsciscintilla.h>
#include <Scintilla.h>

// Номера маркеров. В NDD заняты: 1 — закладки (bookmark), 25..31 — сворачивание кода (Scintilla),
// поэтому для сравнения берём 10..14. Поля (margin) не трогаем: все маркеры — подсветка строки,
// а margin 2 в NDD отвечает за сворачивание.
static const int MK_ADDED   = 10; // строка есть только в этом документе (зелёная)
static const int MK_REMOVED = 11; // строка есть только в эталоне (красная)
static const int MK_CHANGED = 12; // строка изменена (оранжевая)
static const int MK_GAP     = 13; // в эталоне здесь есть строки, которых нет в этом документе (красное подчёркивание)
static const int MK_FILLER  = 14; // пустая строка-заполнитель в окне «две панели» (серая)
static const int IND_INTRA  = 9;  // индикатор внутристрочных отличий (0..7 — лексеры, 8 — INDIC_CONTAINER)
static const unsigned int MK_MASK = (1u << MK_ADDED) | (1u << MK_REMOVED) | (1u << MK_CHANGED) | (1u << MK_GAP);

// Цвета в формате Scintilla: 0xBBGGRR
static const int CLR_ADDED   = 0x50C850;
static const int CLR_REMOVED = 0x4646E6;
static const int CLR_CHANGED = 0x28AAF0;
static const int CLR_FILLER  = 0x909090;
static const int CLR_INTRA   = 0x2850E6; // внутристрочные отличия (насыщенный оранжево-красный)
static const int MK_ALPHA    = 80;

inline void cmpDefineMarker(QsciScintilla* ed, int marker, int symbol, int color)
{
	ed->SendScintilla(SCI_MARKERDEFINE, (unsigned long)marker, (long)symbol);
	ed->SendScintilla(SCI_MARKERSETBACK, (unsigned long)marker, (long)color);
	ed->SendScintilla(SCI_MARKERSETFORE, (unsigned long)marker, (long)color);
	ed->SendScintilla(SCI_MARKERSETALPHA, (unsigned long)marker, (long)MK_ALPHA);
}

inline void cmpDefineAllMarkers(QsciScintilla* ed)
{
	cmpDefineMarker(ed, MK_ADDED,   SC_MARK_BACKGROUND, CLR_ADDED);
	cmpDefineMarker(ed, MK_REMOVED, SC_MARK_BACKGROUND, CLR_REMOVED);
	cmpDefineMarker(ed, MK_CHANGED, SC_MARK_BACKGROUND, CLR_CHANGED);
	cmpDefineMarker(ed, MK_GAP,     SC_MARK_UNDERLINE,  CLR_REMOVED);
	cmpDefineMarker(ed, MK_FILLER,  SC_MARK_BACKGROUND, CLR_FILLER);
}
