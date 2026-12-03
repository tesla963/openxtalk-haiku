/* Minimal headless MCFontlist for _HAIKU_SERVER (no GUI/GTK/X11) */
#ifndef __MC_SRV_FONTLIST_H__
#define __MC_SRV_FONTLIST_H__

#include <foundation.h>
#include "sysdefs.h"

class MCFontlist
{
public:
	MCFontlist() {}
	~MCFontlist() {}
	MCFontStruct *getfont(MCNameRef p_name, uint16_t p_size, uint16_t p_style, Boolean p_for_printer)
	{
		static MCFontStruct s_dummy = { 0 };
		s_dummy.size = p_size ? p_size : 12;
		s_dummy.m_ascent = 10;
		s_dummy.m_descent = 2;
		s_dummy.m_leading = 2;
		s_dummy.m_xheight = 6;
		return &s_dummy;
	}
	bool getfontnames(MCStringRef p_type, MCListRef & r_names) { r_names = MCValueRetain(kMCEmptyList); return true; }
	bool getfontsizes(MCStringRef p_fname, MCListRef & r_sizes) { r_sizes = MCValueRetain(kMCEmptyList); return true; }
	bool getfontstyles(MCStringRef p_fname, uint16_t p_size, MCListRef & r_styles) { r_styles = MCValueRetain(kMCEmptyList); return true; }
	bool getfontfaces(MCStringRef p_fname, MCListRef & r_faces) { r_faces = MCValueRetain(kMCEmptyList); return true; }
	bool getfontstructinfo(MCNameRef & r_name, uint16_t & r_size, uint16_t & r_style, Boolean & r_for_printer, MCFontStruct * p_font)
	{
		r_name = kMCEmptyName;
		r_size = p_font ? p_font->size : 12;
		r_style = 0;
		r_for_printer = False;
		return true;
	}
};

#endif
