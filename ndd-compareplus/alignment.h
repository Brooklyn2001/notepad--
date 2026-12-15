// Выравнивание двух текстов для просмотра «две панели рядом».
// Не зависит от Qt: работает только с результатом диф-ядра (diff_results) и количеством строк.
//
// Строки обеих панелей идут «ряд в ряд». В блоке отличий более короткая сторона добивается
// пустыми строками-заполнителями (a/b == -1), поэтому равные строки всегда оказываются
// на одной высоте и синхронная прокрутка сводится к одинаковой первой видимой строке.
#pragma once

#include <algorithm>
#include <cstddef>
#include <vector>

#include "diff/diff_types.h"

enum AlignMark
{
	ALN_NONE    = 0,
	ALN_ADDED   = 1, // строка есть только в левом документе
	ALN_REMOVED = 2, // строка есть только в правом документе (эталоне)
	ALN_CHANGED = 3  // строка изменена
};

struct AlignedRow
{
	intptr_t a = -1;           // индекс строки левого текста или -1 (заполнитель)
	intptr_t b = -1;           // индекс строки правого текста или -1 (заполнитель)
	int markA = ALN_NONE;
	int markB = ALN_NONE;
};

struct Alignment
{
	std::vector<AlignedRow> rows;
	std::vector<size_t> blockStarts; // номер ряда, с которого начинается каждый блок отличий
};

inline Alignment buildAlignment(intptr_t aCount, intptr_t bCount, const diff_results& diffs)
{
	Alignment al;
	al.rows.reserve(static_cast<size_t>(std::max(aCount, bCount)));

	intptr_t ai = 0, bi = 0;

	auto pushEqual = [&](intptr_t aEnd, intptr_t bEnd)
	{
		while (ai < aEnd && bi < bEnd)
		{
			AlignedRow r;
			r.a = ai++;
			r.b = bi++;
			al.rows.push_back(r);
		}
	};

	for (const auto& d : diffs)
	{
		pushEqual(d.a.s, d.b.s);

		// Обычно здесь ai == d.a.s и bi == d.b.s. Если вдруг нет (рассинхрон диапазонов),
		// лишние строки просто входят в блок, ничего не теряется.
		const intptr_t la = d.a.e - ai;
		const intptr_t lb = d.b.e - bi;
		const intptr_t n = std::max(la, lb);

		if (n <= 0)
			continue;

		al.blockStarts.push_back(al.rows.size());

		for (intptr_t k = 0; k < n; ++k)
		{
			AlignedRow r;
			if (k < la)
			{
				r.a = ai + k;
				r.markA = (lb > 0) ? ALN_CHANGED : ALN_ADDED;
			}
			if (k < lb)
			{
				r.b = bi + k;
				r.markB = (la > 0) ? ALN_CHANGED : ALN_REMOVED;
			}
			al.rows.push_back(r);
		}

		ai = std::max(ai, d.a.e);
		bi = std::max(bi, d.b.e);
	}

	pushEqual(aCount, bCount);

	// Страховка: хвост, если счётчики не сошлись.
	if (ai < aCount || bi < bCount)
	{
		al.blockStarts.push_back(al.rows.size());
		while (ai < aCount || bi < bCount)
		{
			AlignedRow r;
			if (ai < aCount) { r.a = ai++; r.markA = ALN_ADDED; }
			if (bi < bCount) { r.b = bi++; r.markB = ALN_REMOVED; }
			al.rows.push_back(r);
		}
	}

	return al;
}
