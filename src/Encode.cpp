#include "Encode.h"
#include <QStringDecoder>
#include <QStringEncoder>
#include <uchardet.h>
#include <QtDebug>

namespace {

// ConvertInvalidToNull обязателен: без него декодер молча подставляет U+FFFD
// и hasError() не взводится на невалидных последовательностях.
constexpr QStringConverter::Flags kDecFlags = QStringConverter::Flag::ConvertInvalidToNull;

// Имя конвертера QStringConverter (требует ICU в Qt) для однобайтовых/азиатских кодировок.
// nullptr — встроенные (Utf8/Utf16) или неизвестные кодировки.
const char* converterName(CODE_ID code)
{
	switch (code)
	{
	case GBK:       return "GBK";
	case EUC_JP:    return "EUC-JP";
	case Shift_JIS: return "Shift-JIS";
	case EUC_KR:    return "EUC-KR";
	case KOI8_R:    return "KOI8-R";
	case TSCII:     return "TSCII";
	case TIS_620:   return "TIS-620";
	case BIG5:      return "Big5-HKSCS";
	case CP1251:    return "windows-1251";
	case CP866:     return "IBM866";
	case ISO8859_5: return "ISO-8859-5";
	default:        return nullptr;
	}
}

QStringDecoder makeDecoder(CODE_ID code)
{
	switch (code)
	{
	case UNICODE_LE: return QStringDecoder(QStringConverter::Utf16LE, kDecFlags);
	case UNICODE_BE: return QStringDecoder(QStringConverter::Utf16BE, kDecFlags);
	case UTF8_NOBOM:
	case UTF8_BOM:   return QStringDecoder(QStringConverter::Utf8, kDecFlags);
	default:
		if (const char* name = converterName(code))
			return QStringDecoder(name, kDecFlags);
		return QStringDecoder(QStringConverter::Utf8, kDecFlags); // неизвестные — UTF-8 (прежнее поведение)
	}
}

QStringEncoder makeEncoder(CODE_ID code)
{
	switch (code)
	{
	case UNICODE_LE: return QStringEncoder(QStringConverter::Utf16LE);
	case UNICODE_BE: return QStringEncoder(QStringConverter::Utf16BE);
	case UTF8_NOBOM:
	case UTF8_BOM:   return QStringEncoder(QStringConverter::Utf8);
	default:
		if (const char* name = converterName(code))
			return QStringEncoder(name);
		return QStringEncoder(QStringConverter::Utf8);
	}
}

// Декодирование целого буфера с проверкой валидности (аналог прежнего invalidChars > 0).
bool decodeBytes(CODE_ID code, const char* p, int length, QString& out)
{
	QStringDecoder dec = makeDecoder(code);
	if (!dec.isValid())
		return false;
	out = dec(QByteArrayView(p, length));
	return !dec.hasError();
}

} // namespace

/* 检查字符串编码的类。看了大量文献，结论如下：
*如果是UTF BOM格式，或者UNICODE格式，其文件头部前几个字节（2-3）有一定的标识。由此标识直接按对应编码处理。
*如果没有标识，默认就是UTF8(NO BOM) 与 ANSI(现在只考虑GBK）进行对比。
*此时需要做统计分析。对所有行进行UTF8解析，如果按照UTF8解析错位再按照GBK解析。如果解析出GBK那么大概率认为文件是GBK编码的。
*/

Encode::Encode()
{

}

Encode::~Encode()
{

}

CODE_ID Encode::getCodeByName(QString name)
{
	CODE_ID id;

	if (name == "unknown")
	{
		id = CODE_ID::UNKOWN;
	}
	else if (name == "UTF16-LE")
	{
		id = CODE_ID::UNICODE_LE;
	}
	else if (name == "UTF16-BE")
	{
		id = CODE_ID::UNICODE_BE;
	}
	else if (name == "UTF8")
	{
		id = CODE_ID::UTF8_NOBOM;
	}
	else if (name == "UTF8-BOM")
	{
		id = CODE_ID::UTF8_BOM;
	}
	else if (name == "GBK")
	{
		id = CODE_ID::GBK;
	}
	else if (name == "EUC-JP")
	{
		id = CODE_ID::EUC_JP;
	}
	else if (name == "Shift-JIS")
	{
		id = CODE_ID::Shift_JIS;
	}
	else if (name == "EUC-KR")
	{
		id = CODE_ID::EUC_KR;
	}
	else if (name == "KOI8-R")
	{
		id = CODE_ID::KOI8_R;
	}
	else if (name == "TSCII")
	{
		id = CODE_ID::TSCII;
	}
	else if (name == "TIS-620")
	{
		id = CODE_ID::TIS_620;
	}
	else if (name == "Windows-1251")
	{
		id = CODE_ID::CP1251;
	}
	else if (name == "CP866")
	{
		id = CODE_ID::CP866;
	}
	else if (name == "ISO-8859-5")
	{
		id = CODE_ID::ISO8859_5;
	}
	else
	{
		id = CODE_ID::UNKOWN;
	}

	return id;

}

QString Encode::getLineEndById(RC_LINE_FORM id)
{
	QString ret;

	switch (id)
	{
	case PAD_LINE:
	case UNKNOWN_LINE:
#ifdef WIN32
		ret = "Windows(CR LF)";
#else
		ret = "Unix(LF)";
#endif
		ret = "NULL";
		break;
	case UNIX_LINE:
		ret = "Unix(LF)";
		break;
	case DOS_LINE:
		ret = "Windows(CR LF)";
		break;
	case MAC_LINE:
		ret = "Mac(CR)";
		break;
	default:
		break;
	}
	return  ret;
}

QString Encode::getCodeNameById(CODE_ID id)
{
	QString ret;

	switch (id)
	{
	case UNKOWN:
		ret = "unknown";
		break;
	case ANSI:
		ret = "unknown";
		break;
	case UNICODE_LE:
		ret = "UTF16-LE";
		break;
	case UNICODE_BE:
		ret = "UTF16-BE";
		break;
	case UTF8_NOBOM:
		ret = "UTF8";
		break;
	case UTF8_BOM:
		ret = "UTF8-BOM";
		break;
	case GBK:
		ret = "GBK";
		break;
	case EUC_JP:
		ret = "EUC-JP";
		break;
	case Shift_JIS:
		ret = "Shift-JIS";
		break;
	case EUC_KR:
		ret = "EUC-KR";
		break;
	case KOI8_R:
		ret = "KOI8-R";
		break;
	case TSCII:
		ret = "TSCII";
		break;
	case TIS_620:
		ret = "TIS-620";
		break;
	case BIG5:
		ret = "BIG5-HKSCS";
		break;
	case CP1251:
		ret = "Windows-1251";
		break;
	case CP866:
		ret = "CP866";
		break;
	case ISO8859_5:
		ret = "ISO-8859-5";
		break;
	default:
		ret = "unknown";
		break;
	}

	return ret;
}

QByteArray Encode::getEncodeStartFlagByte(CODE_ID code)
{
	QByteArray ret;

	switch (code)
	{
		case UNICODE_LE:
		{
			ret.append((char)0xFF);
			ret.append((char)0xFE);
		}
		break;

		case UNICODE_BE:
		{
		ret.append((char)0xFE);
		ret.append((char)0xFF);
		}
		break;

		case UTF8_BOM:
		{
			ret.append((char)0xEF);
			ret.append((char)0xBB);
			ret.append((char)0xBF);
		}
		break;

		default:
			break;
	}

	return ret;
}

CODE_ID Encode::DetectEncode(const uchar* pBuffer, int length, int &skip)
{
	if (pBuffer[0] == 0xFF && pBuffer[1] == 0xFE)
	{
		skip = 2;
		return CODE_ID::UNICODE_LE; //skip 2
	}
	if (pBuffer[0] == 0xFE && pBuffer[1] == 0xFF)
	{
		skip = 2;
		return CODE_ID::UNICODE_BE; //skip 2
	}
	if (pBuffer[0] == 0xEF && pBuffer[1] == 0xBB && pBuffer[2] == 0xBF)
	{
		skip = 3;
		return CODE_ID::UTF8_BOM; //skip 3 with BOM
	}

	// 不能知道是不是UTF8
	CODE_ID code = CheckUnicodeWithoutBOM(pBuffer, length);

	skip = 0;
	return code; //skip 0

}

bool Encode::tranGbkToUNICODE(const char* pText, int length, QString &out)
{
	return decodeBytes(CODE_ID::GBK, pText, length, out);
}

bool Encode::tranUtf8ToUNICODE(const char* pText, int length, QString &out)
{
	return decodeBytes(CODE_ID::UTF8_NOBOM, pText, length, out);
}

//与getCodeNameById类似，但是返回的是QT系统支持的编码的字符串名称
QString Encode::getQtCodecNameById(CODE_ID id)
{
	QString ret;

	switch (id)
	{
	case UNKOWN:
	case ANSI:
		ret = "unknown";
		break;
	case UNICODE_LE:
		ret = "UTF16-LE";
		break;
	case UNICODE_BE:
		ret = "UTF16-BE";
		break;
	case UTF8_NOBOM://qt没有这种
	case UTF8_BOM:
		ret = "UTF8";
		break;
	case GBK:
		ret = "GBK";
		break;
	case EUC_JP:
		ret = "EUC-JP";
		break;
	case Shift_JIS:
		ret = "Shift-JIS";
		break;
	case EUC_KR:
		ret = "EUC-KR";
		break;
	case KOI8_R:
		ret = "KOI8-R";
		break;
	case TSCII:
		ret = "TSCII";
		break;
	case TIS_620:
		ret = "TIS-620";
		break;
	case BIG5:
		ret = "Big5-HKSCS";
		break;
	case CP1251:
		ret = "windows-1251";
		break;
	case CP866:
		ret = "IBM866";
		break;
	case ISO8859_5:
		ret = "ISO-8859-5";
		break;
	default:
		ret = "unknown";
		break;
	}

	return ret;
}

//将指定编码的字符串转换到unicode
bool Encode::tranStrToUNICODE(CODE_ID code, const char* pText, int length, QString &out)
{
	if (length < 0)
	{
		return false;
	}

	return decodeBytes(code, pText, length, out);
}

// Кодирование QString в байты целевой кодировки. BOM НЕ добавляется — вызывающий код
// пишет его явно через getEncodeStartFlagByte (единая политика для UTF8_BOM/UNICODE_LE/BE).
QByteArray Encode::fromUnicode(CODE_ID code, const QString& text)
{
	QStringEncoder enc = makeEncoder(code);
	if (!enc.isValid())
		enc = QStringEncoder(QStringConverter::Utf8);
	return enc(QStringView(text));
}

/* 这里其实是穷举字符串的字符编码；ASNI utf8。目前只检测GBK和utf8;其它语种没有穷举
*GB2312 GBK GB18030 三种差别见https://cloud.tencent.com/developer/article/1343240
*关于编码的详细说明，见https://blog.csdn.net/libaineu2004/article/details/19245205
*/
//这里是有限检查utf8的，如果出现gbk，说明一定不是utf8，因为utf8检查到错误码。
CODE_ID Encode::CheckUnicodeWithoutBOM(const uchar* pText, int length)
{
	QStringDecoder u8(QStringConverter::Utf8, kDecFlags);
	const QString text = u8(QByteArrayView(reinterpret_cast<const char*>(pText), length));
	Q_UNUSED(text); // результат обязан материализоваться, иначе hasError() не взводится
	if (u8.hasError()) {
		/*不是UTF-8格式的文件，这里优先判断是不是UTF8，再判断是不是GBK；我们先做中文版；如果后续要做
		*国际版，其实不应该只检查GBK，而是应该检查本地ASCI码，包括ascii码*/
		//Приоритет статистического детектора (uchardet) над GBK: двухбайтовый GBK
		//считает валидными почти любые байты >= 0x80 и «съедал» кириллицу.
		const QByteArray sample(reinterpret_cast<const char*>(pText), qMin(length, 65536));
		const CODE_ID detected = detectByUchardet(sample);
		if (detected != CODE_ID::UNKOWN)
		{
			return detected;
		}

		QStringDecoder gbk = makeDecoder(CODE_ID::GBK);
		const QString gbkText = gbk(QByteArrayView(reinterpret_cast<const char*>(pText), length));
		Q_UNUSED(gbkText);
		if (!gbk.isValid() || gbk.hasError()) {
			return CODE_ID::ANSI;
		}
		else
		{
			return CODE_ID::GBK;
		}
	}

	return CODE_ID::UTF8_NOBOM;
}

CODE_ID Encode::CheckUnicodeWithoutBOM(const uchar* pText, int length, QString &outUnicodeText)
{
	QStringDecoder u8(QStringConverter::Utf8, kDecFlags);
	outUnicodeText = u8(QByteArrayView(reinterpret_cast<const char*>(pText), length));
	if (u8.hasError()) {
		/*不是UTF-8格式的文件，这里优先判断是不是UTF8，再判断是不是GBK；我们先做中文版；如果后续要做
		*国际版，其实不应该只检查GBK，而是因为检查本地ASCI码，包括ascii码*/
		//Приоритет статистического детектора (uchardet) над GBK: двухбайтовый GBK
		//считает валидными почти любые байты >= 0x80 и «съедал» кириллицу.
		const QByteArray sample(reinterpret_cast<const char*>(pText), qMin(length, 65536));
		const CODE_ID detected = detectByUchardet(sample);
		if (detected != CODE_ID::UNKOWN)
		{
			tranStrToUNICODE(detected, reinterpret_cast<const char*>(pText), length, outUnicodeText);
			return detected;
		}

		QStringDecoder gbk = makeDecoder(CODE_ID::GBK);
		QString gbkStr = gbk(QByteArrayView(reinterpret_cast<const char*>(pText), length));
		if (!gbk.isValid() || gbk.hasError()) {
			//如果也不是gbk，姑且按照utf8直接返回
			return CODE_ID::ANSI;
		}
		else
		{
			outUnicodeText = gbkStr;
			return CODE_ID::GBK;
		}
	}

	return CODE_ID::UTF8_NOBOM;
}

//检查是否全是ascii字符码
bool Encode::CheckTextIsAllAscii(const uchar* pText, int length)
{
	for (int i = 0; i < length; ++i)
	{
		if (*(pText + i) < 0 || *(pText + i) > 0x7F)
		{
			return false;
		}
	}
	return true;
}

bool Encode::isInvalidUtf8(const QByteArray& text)
{
	QStringDecoder u8(QStringConverter::Utf8, kDecFlags);
	const QString s = u8(QByteArrayView(text.constData(), text.size()));
	Q_UNUSED(s);
	return u8.hasError();
}

/* Определение кодировки по образцу через uchardet (вендоренный Mozilla universalchardet).
* В отличие от прежнего guessCyrillicCode(), использует биграммные модели языков
* (в т.ч. кириллические: windows-1251, KOI8-R, IBM866, ISO-8859-5, IBM855, x-mac-cyrillic)
* и порог уверенности: ниже 0.60 uchardet возвращает пустую строку — мы отдаём UNKOWN,
* и вызывающий код сохраняет прежнее поведение. Кодировки без соответствия в CODE_ID
* (Latin-1, windows-1252, IBM855, x-mac-cyrillic и др.) тоже дают UNKOWN.
*/
CODE_ID Encode::detectByUchardet(const QByteArray& sample)
{
	uchardet_t ud = uchardet_new();
	uchardet_handle_data(ud, sample.constData(), static_cast<size_t>(sample.size()));
	uchardet_data_end(ud);
	const char* cs = uchardet_get_charset(ud);

	CODE_ID id = CODE_ID::UNKOWN;
	if (cs != nullptr && cs[0] != '\0')
	{
		const QByteArray name = QByteArray(cs).toLower();
		if (name == "windows-1251")    id = CODE_ID::CP1251;
		else if (name == "koi8-r")     id = CODE_ID::KOI8_R;
		else if (name == "ibm866")     id = CODE_ID::CP866;
		else if (name == "iso-8859-5") id = CODE_ID::ISO8859_5;
		else if (name == "gb2312" || name == "gbk" || name == "gb18030") id = CODE_ID::GBK;
		else if (name == "big5")       id = CODE_ID::BIG5;
		else if (name == "euc-jp")     id = CODE_ID::EUC_JP;
		else if (name == "shift_jis")  id = CODE_ID::Shift_JIS;
		else if (name == "euc-kr")     id = CODE_ID::EUC_KR;
		else if (name == "tis-620")    id = CODE_ID::TIS_620;
		//UTF-8 здесь не возвращаем: вызывающий код уже проверил UTF-8 отдельно.
	}

	uchardet_delete(ud);
	return id;
}
