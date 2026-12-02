#pragma once
#include "ipdf_base.h"

#ifndef PDSDKEXPORT
#define PDSDKEXPORT
#endif

class IPDF_Document;
class IPDF_Page;
class IPDF_DIBitmap;

/**
 * @name Form field types.
 * 取值与 PDFium 的 FPDF_FORMFIELD_* 一致。
 */
/*@{*/
#define PDSDK_FORMFIELD_UNKNOWN			0	/**< Unknown. */
#define PDSDK_FORMFIELD_PUSHBUTTON		1	/**< Push button. */
#define PDSDK_FORMFIELD_CHECKBOX		2	/**< Check box. */
#define PDSDK_FORMFIELD_RADIOBUTTON		3	/**< Radio button. */
#define PDSDK_FORMFIELD_COMBOBOX		4	/**< Combo box. */
#define PDSDK_FORMFIELD_LISTBOX			5	/**< List box. */
#define PDSDK_FORMFIELD_TEXTFIELD		6	/**< Text field. */
/*@}*/

/**
 * @name Modifier keys carried by mouse/keyboard events.
 * 取值与 PDFium 的 FWL_EVENTFLAG_* 低三位一致。
 */
/*@{*/
#define PDSDK_FORM_MOD_SHIFT			0x0001
#define PDSDK_FORM_MOD_CONTROL			0x0002
#define PDSDK_FORM_MOD_ALT				0x0004
/*@}*/

/**
 * @brief 构造 SetHighlightColor 要的颜色值。
 *
 * 底层是 Windows COLORREF 布局（0x00BBGGRR）—— 和 `RGB(r,g,b)` 宏等价。
 * 跨平台代码用这个宏，不要直接写 0xRRGGBB。
 */
#define PDSDK_RGB(r, g, b) \
	((unsigned int)((((r) & 0xFF)) | (((g) & 0xFF) << 8) | (((b) & 0xFF) << 16)))

/**
 * @brief Local system time (mirrors PDFium FPDF_SYSTEMTIME).
 * @note wYear 是完整年份（不是“距 1900 年”）。
 */
typedef struct _PDSDK_SystemTime
{
	unsigned short wYear;
	unsigned short wMonth;
	unsigned short wDayOfWeek;
	unsigned short wDay;
	unsigned short wHour;
	unsigned short wMinute;
	unsigned short wSecond;
	unsigned short wMilliseconds;
} PDSDK_SystemTime;

/**
 * @brief Form fill callbacks implemented by the host application.
 *
 * MVP：只保留重绘 / 变更 / 光标 / 本地时间四类回调，不接 JavaScript。
 * 结构体由调用方持有；PDSDK_NewFormFillEnvironment() 会**拷贝**一份，
 * 返回后即可释放。除 GetLocalTime 外，回调都可以为 NULL（不做任何事）。
 */
typedef struct _PDSDK_FORMFILLINFO
{
	/** 结构版本，必须为 1。 */
	int version;

	/** 宿主数据，原样回传给每个回调。 */
	void* pUserData;

	/**
	 * @brief 请求宿体重绘页面的一块区域。
	 *
	 * @param[in] pUserData		The host data.
	 * @param[in] page			The page being edited/rendered. 就是最近一次调用
	 *							交互/绘制接口时传入的 IPDF_Page*；未知时为 NULL。
	 * @param[in] left			PDF 用户坐标。
	 * @param[in] top
	 * @param[in] right
	 * @param[in] bottom
	 *
	 * @note 重绘的方式是：先把页面内容渲染到 IPDF_DIBitmap，再调用
	 *       IPDF_FormFill::DrawFields() 把字段叠上去。
	 */
	void (*Invalidate)(void* pUserData, IPDF_Page* page, double left, double top, double right, double bottom);

	/** @brief 某个字段的值发生了变化（宿主可据此置脏、触发保存）。 */
	void (*OnChange)(void* pUserData);

	/**
	 * @brief 设置鼠标光标。
	 * @param[in] cursor_type	0 箭头 / 1 西北-东南 / 2 东北-西南 / 3 竖线（文本）/ 4 横线 / 5 手型。
	 */
	void (*SetCursor)(void* pUserData, int cursor_type);

	/** @brief 返回本地时间（日期/时间字段用）。 */
	PDSDK_SystemTime (*GetLocalTime)(void* pUserData);
} PDSDK_FORMFILLINFO;

/**
 * @brief AcroForm 表单填充接口。
 *
 * 支持文本框 / 复选框 / 单选 / 下拉 / 列表 / 按钮的渲染与交互。
 *
 * 典型用法：
 * @code
 *   IPDF_FormFill* pForm = PDSDK_NewFormFillEnvironment(pDoc, &info);
 *   IPDF_Page* pPage = pDoc->GetPage(0);
 *   pForm->OnAfterLoadPage(pPage);			// 每页加载后一次
 *   // 鼠标 / 键盘事件转发给 OnMouseMove / OnLButtonDown / OnKeyDown / OnChar ...
 *   // 绘制：先渲染页面内容，再叠加字段
 *   pForm->DrawFields(pPage, pBitmap, 0);
 *   pForm->OnBeforeClosePage(pPage);			// 每页关闭前一次
 *   pForm->Release();
 * @endcode
 *
 * @note 生命周期：**必须先 Release 本对象，再释放 IPDF_Page / IPDF_Document** ——
 *       引擎内部持有页面指针，顺序反了会访问已释放的内存。
 * @note 不支持 JavaScript 动作（计算 / 校验 / 按钮脚本），也不支持 XFA。
 */
class IPDF_FormFill
{
public:
	/** 释放本对象（同时关闭表单环境）。 */
	virtual void Release() = 0;

	/**
	 * @brief 文档里有多少个 AcroForm 字段。
	 * @return 字段数；0 表示没有表单（宿主就不必再绘制/转发事件）。
	 */
	virtual int CountFormFields() = 0;

	/** @brief 页面加载完成、开始交互/绘制前调用。 */
	virtual void OnAfterLoadPage(IPDF_Page* page) = 0;

	/** @brief 页面即将关闭时调用。 */
	virtual void OnBeforeClosePage(IPDF_Page* page) = 0;

	/**
	 * @brief 判断某点是否落在表单字段上。
	 * @return PDSDK_FORMFIELD_* 字段类型；没有字段时返回 -1。
	 */
	virtual int HasFormFieldAtPoint(IPDF_Page* page, double page_x, double page_y) = 0;

	/**
	 * @brief 判断某点是不是“日期域”，并取格式与当前值。
	 *
	 * 日期域 = 文本域 + `/AA` 里的 `AFDate_FormatEx` / `AFDate_KeystrokeEx` 脚本
	 * （Acrobat / Foxit 表单设计器生成的日期控件都是这个形态）。
	 * 宿主据此弹日期选择器。
	 *
	 * @param[out] format_out	格式串，如 L"yy/m/d"；缓冲至少 64 个 wchar_t。
	 * @param[out] value_out	当前值；缓冲至少 256 个 wchar_t。
	 * @return 1 = 日期域；0 = 有字段但不是日期域或只读；-1 = 该点没有字段。
	 */
	virtual int GetDateFieldInfo(IPDF_Page* page, double page_x, double page_y,
		wchar_t* format_out, int format_len,
		wchar_t* value_out, int value_len) = 0;

	/**
	 * @brief 设置 (x,y) 处字段的值（走字段通知、会重建外观）。
	 * @return 1 成功；0 失败（该点没有字段）。
	 */
	virtual int SetFieldValueAtPoint(IPDF_Page* page, double page_x, double page_y,
		const wchar_t* value) = 0;

	/**
	 * @brief 当前是否有字段处于焦点（编辑中）。
	 *
	 * 宿主在把点击交给 OnLButtonDown 之后用它同步自己的“编辑中”状态：
	 * 下拉/列表的弹出列表在字段矩形之外，点击列表会落到字段外，
	 * 不能因此就认为已经退出编辑。
	 */
	virtual int HasFocusedField() = 0;

	/** @brief 鼠标移动。@return 1 表示事件已被字段消费。 */
	virtual int OnMouseMove(IPDF_Page* page, int modifier, double page_x, double page_y) = 0;

	/** @brief 左键按下。@param[in] modifier PDSDK_FORM_MOD_* 的组合。 */
	virtual int OnLButtonDown(IPDF_Page* page, int modifier, double page_x, double page_y) = 0;

	/** @brief 左键抬起。 */
	virtual int OnLButtonUp(IPDF_Page* page, int modifier, double page_x, double page_y) = 0;

	/** @brief 按键按下。@param[in] key_code 虚拟键码（VK_*）。 */
	virtual int OnKeyDown(IPDF_Page* page, int key_code, int modifier) = 0;

	/** @brief 按键抬起。 */
	virtual int OnKeyUp(IPDF_Page* page, int key_code, int modifier) = 0;

	/** @brief 字符输入。@param[in] char_code Unicode 码点。 */
	virtual int OnChar(IPDF_Page* page, int char_code, int modifier) = 0;

	/** @brief 取消当前字段的焦点（例如切换到别的工具时）。 */
	virtual int ForceToKillFocus() = 0;

	/**
	 * @brief 把表单字段画到已经渲染好页面内容的位图上。
	 *
	 * @param[in] page		The page to draw.
	 * @param[in] bitmap	The bitmap, usually the same one page content was rendered into.
	 * @param[in] rotate	0 / 90 / 180 / 270.
	 *
	 * @note 位图必须能覆盖整页显示区域（start_x = start_y = 0，
	 *       size = 位图宽高）；透明区域按位图自身格式处理。
	 */
	virtual void DrawFields(IPDF_Page* page, IPDF_DIBitmap* bitmap, int rotate = 0) = 0;

	/**
	 * @brief DrawFields 的完整版：页面在画布（位图）里只占一块矩形。
	 *
	 * @param[in] left		页面左上角在位图中的 X（设备像素）。
	 * @param[in] top		页面左上角在位图中的 Y。
	 * @param[in] width		页面在位图中的宽度。
	 * @param[in] height	页面在位图中的高度。
	 * @param[in] rotate	0 / 90 / 180 / 270。
	 *
	 * @note 多页连续显示的宿主用这个重载；矩形要与渲染页面内容时用的
	 *       IPDF_Page::GetDisplayMatrix() 参数一致，否则字段会错位。
	 */
	virtual void DrawFields(IPDF_Page* page, IPDF_DIBitmap* bitmap,
		int left, int top, int width, int height, int rotate) = 0;

	/**
	 * @brief 设置某类字段的高亮底色。
	 * @param[in] field_type	PDSDK_FORMFIELD_*；PDSDK_FORMFIELD_UNKNOWN(0) = 所有类型。
	 * @param[in] color			用 PDSDK_RGB(r, g, b) 构造（底层是 COLORREF 的 0x00BBGGRR）。
	 */
	virtual void SetHighlightColor(int field_type, unsigned int color) = 0;

	/** @brief 设置高亮透明度，0~255。 */
	virtual void SetHighlightAlpha(unsigned char alpha) = 0;

	/** @brief 关闭字段高亮。 */
	virtual void RemoveHighlight() = 0;
};

/**
 * @brief 创建表单填充环境。
 *
 * @param[in] doc		The document to fill. Must be opened already.
 * @param[in] info		Callbacks. version must be 1.
 * @return The form fill instance. NULL for failure.
 * @note 调用 IPDF_FormFill::Release() 释放。
 * @note 不支持 JavaScript 动作与 XFA；只处理 AcroForm。
 */
extern "C" PDSDKEXPORT IPDF_FormFill* PDSDK_NewFormFillEnvironment(IPDF_Document* doc, const PDSDK_FORMFILLINFO* info);
