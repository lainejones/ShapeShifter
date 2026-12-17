/* Automatically generated header (sfdc 1.15)! Do not edit! */

#ifndef _INLINE_MUIMASTER_H
#define _INLINE_MUIMASTER_H

/* Zune68: the varargs calls MUI_NewObject, MUI_MakeObject, MUI_Request,
 * MUI_AllocAslRequestTags and MUI_AslRequestTags are real functions from
 * libmui.a (link with -lmui), so the "XxxObject, ..., End" macros of
 * libraries/mui.h work with every GCC. Define MUIMASTER_YES_INLINE_STDARG
 * before including <proto/muimaster.h> to get the inline tag-array macros
 * below instead; they cannot be closed by End, and with GCC 14 and later
 * pointer tag values need an explicit (IPTR) cast. */

#ifndef _SFDC_VARARG_DEFINED
#define _SFDC_VARARG_DEFINED
#ifdef __HAVE_IPTR_ATTR__
typedef APTR _sfdc_vararg __attribute__((iptr));
#else
typedef ULONG _sfdc_vararg;
#endif /* __HAVE_IPTR_ATTR__ */
#endif /* _SFDC_VARARG_DEFINED */

#ifndef __INLINE_MACROS_H
#include <inline/macros.h>
#endif /* !__INLINE_MACROS_H */

#ifndef MUIMASTER_BASE_NAME
#define MUIMASTER_BASE_NAME MUIMasterBase
#endif /* !MUIMASTER_BASE_NAME */

#define MUI_NewObjectA(___classname, ___tags) \
      LP2(0x1e, Object *, MUI_NewObjectA , CONST_STRPTR, ___classname, a0, struct TagItem *, ___tags, a1,\
      , MUIMASTER_BASE_NAME)

#if defined(MUIMASTER_YES_INLINE_STDARG) && !defined(NO_INLINE_STDARG)
#define MUI_NewObject(___classname, ____tag1, ...) \
    ({_sfdc_vararg _tags[] = { ____tag1, __VA_ARGS__ }; MUI_NewObjectA((___classname), (struct TagItem *) _tags); })
#endif /* !NO_INLINE_STDARG */

#define MUI_DisposeObject(___obj) \
      LP1NR(0x24, MUI_DisposeObject , Object *, ___obj, a0,\
      , MUIMASTER_BASE_NAME)

#define MUI_RequestA(___app, ___win, ___flags, ___title, ___gadgets, ___format, ___params) \
      LP7(0x2a, LONG, MUI_RequestA , APTR, ___app, d0, APTR, ___win, d1, LONGBITS, ___flags, d2, CONST_STRPTR, ___title, a0, CONST_STRPTR, ___gadgets, a1, CONST_STRPTR, ___format, a2, APTR, ___params, a3,\
      , MUIMASTER_BASE_NAME)

#if defined(MUIMASTER_YES_INLINE_STDARG) && !defined(NO_INLINE_VARARGS)
#define MUI_Request(___app, ___win, ___flags, ___title, ___gadgets, ___format, ...) \
     ({_sfdc_vararg _args[] = { __VA_ARGS__ }; MUI_RequestA((___app), (___win), (___flags), (___title), (___gadgets), (___format), (APTR) _args); })
#endif /* !NO_INLINE_VARARGS */

#define MUI_AllocAslRequest(___reqType, ___tagList) \
      LP2(0x30, APTR, MUI_AllocAslRequest , ULONG, ___reqType, d0, struct TagItem *, ___tagList, a0,\
      , MUIMASTER_BASE_NAME)

#if defined(MUIMASTER_YES_INLINE_STDARG) && !defined(NO_INLINE_STDARG)
#define MUI_AllocAslRequestTags(___reqType, ____tag1, ...) \
    ({_sfdc_vararg _tags[] = { ____tag1, __VA_ARGS__ }; MUI_AllocAslRequest((___reqType), (struct TagItem *) _tags); })
#endif /* !NO_INLINE_STDARG */

#define MUI_AslRequest(___requester, ___tagList) \
      LP2(0x36, BOOL, MUI_AslRequest , APTR, ___requester, a0, struct TagItem *, ___tagList, a1,\
      , MUIMASTER_BASE_NAME)

#if defined(MUIMASTER_YES_INLINE_STDARG) && !defined(NO_INLINE_STDARG)
#define MUI_AslRequestTags(___requester, ____tag1, ...) \
    ({_sfdc_vararg _tags[] = { ____tag1, __VA_ARGS__ }; MUI_AslRequest((___requester), (struct TagItem *) _tags); })
#endif /* !NO_INLINE_STDARG */

#define MUI_FreeAslRequest(___requester) \
      LP1NR(0x3c, MUI_FreeAslRequest , APTR, ___requester, a0,\
      , MUIMASTER_BASE_NAME)

#define MUI_Error() \
      LP0(0x42, LONG, MUI_Error ,\
      , MUIMASTER_BASE_NAME)

#define MUI_SetError(___num) \
      LP1(0x48, LONG, MUI_SetError , LONG, ___num, d0,\
      , MUIMASTER_BASE_NAME)

#define MUI_GetClass(___classname) \
      LP1(0x4e, struct IClass *, MUI_GetClass , CONST_STRPTR, ___classname, a0,\
      , MUIMASTER_BASE_NAME)

#define MUI_FreeClass(___classptr) \
      LP1NR(0x54, MUI_FreeClass , struct IClass *, ___classptr, a0,\
      , MUIMASTER_BASE_NAME)

#define MUI_RequestIDCMP(___obj, ___flags) \
      LP2NR(0x5a, MUI_RequestIDCMP , Object *, ___obj, a0, ULONG, ___flags, d0,\
      , MUIMASTER_BASE_NAME)

#define MUI_RejectIDCMP(___obj, ___flags) \
      LP2NR(0x60, MUI_RejectIDCMP , Object *, ___obj, a0, ULONG, ___flags, d0,\
      , MUIMASTER_BASE_NAME)

#define MUI_Redraw(___obj, ___flags) \
      LP2NR(0x66, MUI_Redraw , Object *, ___obj, a0, ULONG, ___flags, d0,\
      , MUIMASTER_BASE_NAME)

#define MUI_CreateCustomClass(___base, ___supername, ___supermcc, ___datasize, ___dispatcher) \
      LP5(0x6c, struct MUI_CustomClass *, MUI_CreateCustomClass , struct Library *, ___base, a0, CONST_STRPTR, ___supername, a1, struct MUI_CustomClass *, ___supermcc, a2, ULONG, ___datasize, d0, APTR, ___dispatcher, a3,\
      , MUIMASTER_BASE_NAME)

#define MUI_DeleteCustomClass(___mcc) \
      LP1(0x72, BOOL, MUI_DeleteCustomClass , struct MUI_CustomClass *, ___mcc, a0,\
      , MUIMASTER_BASE_NAME)

#define MUI_MakeObjectA(___type, ___params) \
      LP2(0x78, Object *, MUI_MakeObjectA , LONG, ___type, d0, IPTR *, ___params, a0,\
      , MUIMASTER_BASE_NAME)

#if defined(MUIMASTER_YES_INLINE_STDARG) && !defined(NO_INLINE_VARARGS)
#define MUI_MakeObject(___type, ...) \
     ({_sfdc_vararg _args[] = { __VA_ARGS__ }; MUI_MakeObjectA((___type), (IPTR *) _args); })
#endif /* !NO_INLINE_VARARGS */

#define MUI_Layout(___obj, ___left, ___top, ___width, ___height, ___flags) \
      LP6(0x7e, BOOL, MUI_Layout , Object *, ___obj, a0, LONG, ___left, d0, LONG, ___top, d1, LONG, ___width, d2, LONG, ___height, d3, ULONG, ___flags, d4,\
      , MUIMASTER_BASE_NAME)

#define MUI_Priv1() \
      LP0NR(0x84, MUI_Priv1 ,\
      , MUIMASTER_BASE_NAME)

#define MUI_Priv2() \
      LP0NR(0x8a, MUI_Priv2 ,\
      , MUIMASTER_BASE_NAME)

#define MUI_Priv3() \
      LP0NR(0x90, MUI_Priv3 ,\
      , MUIMASTER_BASE_NAME)

#define MUI_Priv4() \
      LP0NR(0x96, MUI_Priv4 ,\
      , MUIMASTER_BASE_NAME)

#define MUI_ObtainPen(___mri, ___spec, ___flags) \
      LP3(0x9c, LONG, MUI_ObtainPen , struct MUI_RenderInfo *, ___mri, a0, struct MUI_PenSpec *, ___spec, a1, ULONG, ___flags, d0,\
      , MUIMASTER_BASE_NAME)

#define MUI_ReleasePen(___mri, ___pen) \
      LP2NR(0xa2, MUI_ReleasePen , struct MUI_RenderInfo *, ___mri, a0, LONG, ___pen, d0,\
      , MUIMASTER_BASE_NAME)

#define MUI_AddClipping(___mri, ___left, ___top, ___width, ___height) \
      LP5(0xa8, APTR, MUI_AddClipping , struct MUI_RenderInfo *, ___mri, a0, WORD, ___left, d0, WORD, ___top, d1, WORD, ___width, d2, WORD, ___height, d3,\
      , MUIMASTER_BASE_NAME)

#define MUI_RemoveClipping(___mri, ___handle) \
      LP2NR(0xae, MUI_RemoveClipping , struct MUI_RenderInfo *, ___mri, a0, APTR, ___handle, a1,\
      , MUIMASTER_BASE_NAME)

#define MUI_AddClipRegion(___mri, ___r) \
      LP2(0xb4, APTR, MUI_AddClipRegion , struct MUI_RenderInfo *, ___mri, a0, struct Region *, ___r, a1,\
      , MUIMASTER_BASE_NAME)

#define MUI_RemoveClipRegion(___mri, ___handle) \
      LP2NR(0xba, MUI_RemoveClipRegion , struct MUI_RenderInfo *, ___mri, a0, APTR, ___handle, a1,\
      , MUIMASTER_BASE_NAME)

#define MUI_BeginRefresh(___mri, ___flags) \
      LP2(0xc0, BOOL, MUI_BeginRefresh , struct MUI_RenderInfo *, ___mri, a0, ULONG, ___flags, d0,\
      , MUIMASTER_BASE_NAME)

#define MUI_EndRefresh(___mri, ___flags) \
      LP2NR(0xc6, MUI_EndRefresh , struct MUI_RenderInfo *, ___mri, a0, ULONG, ___flags, d0,\
      , MUIMASTER_BASE_NAME)

#define MUI_Show(___obj) \
      LP1(0xd8, ULONG, MUI_Show , Object *, ___obj, a0,\
      , MUIMASTER_BASE_NAME)

#define MUI_Hide(___obj) \
      LP1(0xde, ULONG, MUI_Hide , Object *, ___obj, a0,\
      , MUIMASTER_BASE_NAME)

#define MUI_LayoutObj(___obj, ___left, ___top, ___width, ___height, ___flags) \
      LP6(0xe4, BOOL, MUI_LayoutObj , Object *, ___obj, a0, LONG, ___left, d0, LONG, ___top, d1, LONG, ___width, d2, LONG, ___height, d3, ULONG, ___flags, d4,\
      , MUIMASTER_BASE_NAME)

#define MUI_Offset(___obj, ___x, ___y) \
      LP3NR(0xea, MUI_Offset , Object *, ___obj, a0, LONG, ___x, d0, LONG, ___y, d1,\
      , MUIMASTER_BASE_NAME)

#endif /* !_INLINE_MUIMASTER_H */
