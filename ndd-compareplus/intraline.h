// Внутристрочные отличия двух строк. Не зависит от Qt: работает с UTF-16 (std::u16string).
//
// Строки режутся на токены (слово / пробелы / один знак препинания), токены сопоставляются
// наибольшей общей подпоследовательностью, всё несопоставленное — отличие. Если у строк нет ни одного
// общего токена, внутристрочная подсветка не нужна (вся строка и так помечена) — результат пуст.
#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cwctype>
#include <string>
#include <vector>

struct IntraRange
{
	size_t pos = 0; // индекс UTF-16 единицы
	size_t len = 0;
};

struct IntraResult
{
	std::vector<IntraRange> a; // отличия в первой строке
	std::vector<IntraRange> b; // отличия во второй строке
};

namespace intra_detail
{
	struct Tok
	{
		size_t pos;
		size_t len;
	};

	inline int charClass(char16_t c)
	{
		if (c == u' ' || c == u'\t')
			return 1; // пробелы
		if (c >= 0x80 || c == u'_' || (c >= u'0' && c <= u'9') || (c >= u'a' && c <= u'z') || (c >= u'A' && c <= u'Z'))
			return 0; // слово (включая кириллицу и пары суррогатов)
		return 2;     // знак — отдельный токен
	}

	inline char16_t fold(char16_t c)
	{
		return static_cast<char16_t>(std::towlower(static_cast<wint_t>(c)));
	}

	inline std::vector<Tok> tokenize(const std::u16string& s)
	{
		std::vector<Tok> t;
		size_t i = 0;
		while (i < s.size())
		{
			const int c = charClass(s[i]);
			size_t j = i + 1;
			if (c != 2)
			{
				while (j < s.size() && charClass(s[j]) == c)
					++j;
			}
			t.push_back({ i, j - i });
			i = j;
		}
		return t;
	}

	inline bool tokEq(const std::u16string& a, const Tok& x, const std::u16string& b, const Tok& y, bool ic)
	{
		if (x.len != y.len)
			return false;
		for (size_t k = 0; k < x.len; ++k)
		{
			char16_t p = a[x.pos + k], q = b[y.pos + k];
			if (ic)
			{
				p = fold(p);
				q = fold(q);
			}
			if (p != q)
				return false;
		}
		return true;
	}

	inline void addRange(std::vector<IntraRange>& out, const Tok& t)
	{
		if (!out.empty() && out.back().pos + out.back().len == t.pos)
			out.back().len += t.len;
		else
			out.push_back({ t.pos, t.len });
	}
}

inline IntraResult intralineDiff(const std::u16string& a, const std::u16string& b, bool ignoreCase)
{
	using namespace intra_detail;

	IntraResult res;
	const std::vector<Tok> ta = tokenize(a);
	const std::vector<Tok> tb = tokenize(b);
	const size_t n = ta.size(), m = tb.size();

	std::vector<char> matchA(n, 0), matchB(m, 0);
	size_t matched = 0;

	// Общие начало и конец сопоставляем сразу.
	size_t pre = 0;
	while (pre < n && pre < m && tokEq(a, ta[pre], b, tb[pre], ignoreCase))
	{
		matchA[pre] = matchB[pre] = 1;
		++pre;
		++matched;
	}
	size_t suf = 0;
	while (suf < n - pre && suf < m - pre && tokEq(a, ta[n - 1 - suf], b, tb[m - 1 - suf], ignoreCase))
	{
		matchA[n - 1 - suf] = matchB[m - 1 - suf] = 1;
		++suf;
		++matched;
	}

	const size_t n2 = n - pre - suf, m2 = m - pre - suf;
	if (n2 > 0 && m2 > 0 && n2 * m2 <= 4000000)
	{
		// Таблица наибольшей общей подпоследовательности для середины.
		const size_t W = m2 + 1;
		std::vector<uint16_t> L((n2 + 1) * W, 0);
		for (size_t i = n2; i-- > 0;)
		{
			for (size_t j = m2; j-- > 0;)
			{
				if (tokEq(a, ta[pre + i], b, tb[pre + j], ignoreCase))
					L[i * W + j] = static_cast<uint16_t>(L[(i + 1) * W + j + 1] + 1);
				else
					L[i * W + j] = std::max(L[(i + 1) * W + j], L[i * W + j + 1]);
			}
		}
		size_t i = 0, j = 0;
		while (i < n2 && j < m2)
		{
			if (tokEq(a, ta[pre + i], b, tb[pre + j], ignoreCase))
			{
				matchA[pre + i] = matchB[pre + j] = 1;
				++matched;
				++i;
				++j;
			}
			else if (L[(i + 1) * W + j] >= L[i * W + j + 1])
				++i;
			else
				++j;
		}
	}

	if (matched == 0)
		return res;

	for (size_t i = 0; i < n; ++i)
	{
		if (!matchA[i])
			addRange(res.a, ta[i]);
	}
	for (size_t j = 0; j < m; ++j)
	{
		if (!matchB[j])
			addRange(res.b, tb[j]);
	}
	return res;
}
