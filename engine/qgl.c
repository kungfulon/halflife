#include "quakedef.h"
#include "qgl.h"
#include <SDL2/SDL_video.h>
#include <time.h>

typedef struct
{
	HINSTANCE hInstance;
	void *wndproc;
	HINSTANCE hinstOpenGL;
	qboolean minidriver;
	qboolean allowdisplaydepthchange;
	qboolean mcd_accelerated;
	FileHandle_t log_fp;
} glwstate_t;

glwstate_t glw_state;

BOOL (*qwglSwapBuffers)( HDC );
void (*qglAccum)( GLenum, GLfloat );
void (*qglAlphaFunc)( GLenum, GLclampf );
GLboolean (*qglAreTexturesResident)( GLsizei, const GLuint *, GLboolean * );
void (*qglArrayElement)( GLint );
void (*qglBegin)( GLenum );
void (*qglBindTexture)( GLenum, GLuint );
void (*qglBitmap)( GLsizei, GLsizei, GLfloat, GLfloat, GLfloat, GLfloat, const GLubyte * );
void (*qglBlendFunc)( GLenum, GLenum );
void (*qglCallList)( GLuint );
void (*qglCallLists)( GLsizei, GLenum, const GLvoid * );
void (*qglClear)( GLbitfield );
void (*qglClearAccum)( GLfloat, GLfloat, GLfloat, GLfloat );
void (*qglClearColor)( GLclampf, GLclampf, GLclampf, GLclampf );
void (*qglClearDepth)( GLclampd );
void (*qglClearIndex)( GLfloat );
void (*qglClearStencil)( GLint );
void (*qglClipPlane)( GLenum, const GLdouble * );
void (*qglColor3b)( GLbyte, GLbyte, GLbyte );
void (*qglColor3bv)( const GLbyte * );
void (*qglColor3d)( GLdouble, GLdouble, GLdouble );
void (*qglColor3dv)( const GLdouble * );
void (*qglColor3f)( GLfloat, GLfloat, GLfloat );
void (*qglColor3fv)( const GLfloat * );
void (*qglColor3i)( GLint, GLint, GLint );
void (*qglColor3iv)( const GLint * );
void (*qglColor3s)( GLshort, GLshort, GLshort );
void (*qglColor3sv)( const GLshort * );
void (*qglColor3ub)( GLubyte, GLubyte, GLubyte );
void (*qglColor3ubv)( const GLubyte * );
void (*qglColor3ui)( GLuint, GLuint, GLuint );
void (*qglColor3uiv)( const GLuint * );
void (*qglColor3us)( GLushort, GLushort, GLushort );
void (*qglColor3usv)( const GLushort * );
void (*qglColor4b)( GLbyte, GLbyte, GLbyte, GLbyte );
void (*qglColor4bv)( const GLbyte * );
void (*qglColor4d)( GLdouble, GLdouble, GLdouble, GLdouble );
void (*qglColor4dv)( const GLdouble * );
void (*qglColor4f)( GLfloat, GLfloat, GLfloat, GLfloat );
void (*qglColor4fv)( const GLfloat * );
void (*qglColor4i)( GLint, GLint, GLint, GLint );
void (*qglColor4iv)( const GLint * );
void (*qglColor4s)( GLshort, GLshort, GLshort, GLshort );
void (*qglColor4sv)( const GLshort * );
void (*qglColor4ub)( GLubyte, GLubyte, GLubyte, GLubyte );
void (*qglColor4ubv)( const GLubyte * );
void (*qglColor4ui)( GLuint, GLuint, GLuint, GLuint );
void (*qglColor4uiv)( const GLuint * );
void (*qglColor4us)( GLushort, GLushort, GLushort, GLushort );
void (*qglColor4usv)( const GLushort * );
void (*qglColorMask)( GLboolean, GLboolean, GLboolean, GLboolean );
void (*qglColorMaterial)( GLenum, GLenum );
void (*qglColorPointer)( GLint, GLenum, GLsizei, const GLvoid * );
void (*qglCopyPixels)( GLint, GLint, GLsizei, GLsizei, GLenum );
void (*qglCopyTexImage1D)( GLenum, GLint, GLenum, GLint, GLint, GLsizei, GLint );
void (*qglCopyTexImage2D)( GLenum, GLint, GLenum, GLint, GLint, GLsizei, GLsizei, GLint );
void (*qglCopyTexSubImage1D)( GLenum, GLint, GLint, GLint, GLint, GLsizei );
void (*qglCopyTexSubImage2D)( GLenum, GLint, GLint, GLint, GLint, GLint, GLsizei, GLsizei );
void (*qglCullFace)( GLenum );
void (*qglDeleteLists)( GLuint, GLsizei );
void (*qglDeleteTextures)( GLsizei, const GLuint * );
void (*qglDepthFunc)( GLenum );
void (*qglDepthMask)( GLboolean );
void (*qglDepthRange)( GLclampd, GLclampd );
void (*qglDisable)( GLenum );
void (*qglDisableClientState)( GLenum );
void (*qglDrawArrays)( GLenum, GLint, GLsizei );
void (*qglDrawBuffer)( GLenum );
void (*qglDrawElements)( GLenum, GLsizei, GLenum, const GLvoid * );
void (*qglDrawPixels)( GLsizei, GLsizei, GLenum, GLenum, const GLvoid * );
void (*qglEdgeFlag)( GLboolean );
void (*qglEdgeFlagPointer)( GLsizei, const GLvoid * );
void (*qglEdgeFlagv)( const GLboolean * );
void (*qglEnable)( GLenum );
void (*qglEnableClientState)( GLenum );
void (*qglEnd)( void );
void (*qglEndList)( void );
void (*qglEvalCoord1d)( GLdouble );
void (*qglEvalCoord1dv)( const GLdouble * );
void (*qglEvalCoord1f)( GLfloat );
void (*qglEvalCoord1fv)( const GLfloat * );
void (*qglEvalCoord2d)( GLdouble, GLdouble );
void (*qglEvalCoord2dv)( const GLdouble * );
void (*qglEvalCoord2f)( GLfloat, GLfloat );
void (*qglEvalCoord2fv)( const GLfloat * );
void (*qglEvalMesh1)( GLenum, GLint, GLint );
void (*qglEvalMesh2)( GLenum, GLint, GLint, GLint, GLint );
void (*qglEvalPoint1)( GLint );
void (*qglEvalPoint2)( GLint, GLint );
void (*qglFeedbackBuffer)( GLsizei, GLenum, GLfloat * );
void (*qglFinish)( void );
void (*qglFlush)( void );
void (*qglFogf)( GLenum, GLfloat );
void (*qglFogfv)( GLenum, const GLfloat * );
void (*qglFogi)( GLenum, GLint );
void (*qglFogiv)( GLenum, const GLint * );
void (*qglFrontFace)( GLenum );
void (*qglFrustum)( GLdouble, GLdouble, GLdouble, GLdouble, GLdouble, GLdouble );
GLuint (*qglGenLists)( GLsizei );
void (*qglGenTextures)( GLsizei, GLuint * );
void (*qglGetBooleanv)( GLenum, GLboolean * );
void (*qglGetClipPlane)( GLenum, GLdouble * );
void (*qglGetDoublev)( GLenum, GLdouble * );
GLenum (*qglGetError)( void );
void (*qglGetFloatv)( GLenum, GLfloat * );
void (*qglGetIntegerv)( GLenum, GLint * );
void (*qglGetLightfv)( GLenum, GLenum, GLfloat * );
void (*qglGetLightiv)( GLenum, GLenum, GLint * );
void (*qglGetMapdv)( GLenum, GLenum, GLdouble * );
void (*qglGetMapfv)( GLenum, GLenum, GLfloat * );
void (*qglGetMapiv)( GLenum, GLenum, GLint * );
void (*qglGetMaterialfv)( GLenum, GLenum, GLfloat * );
void (*qglGetMaterialiv)( GLenum, GLenum, GLint * );
void (*qglGetPixelMapfv)( GLenum, GLfloat * );
void (*qglGetPixelMapuiv)( GLenum, GLuint * );
void (*qglGetPixelMapusv)( GLenum, GLushort * );
void (*qglGetPointerv)( GLenum, GLvoid ** );
void (*qglGetPolygonStipple)( GLubyte * );
const GLubyte *(*qglGetString)( GLenum );
void (*qglGetTexEnvfv)( GLenum, GLenum, GLfloat * );
void (*qglGetTexEnviv)( GLenum, GLenum, GLint * );
void (*qglGetTexGendv)( GLenum, GLenum, GLdouble * );
void (*qglGetTexGenfv)( GLenum, GLenum, GLfloat * );
void (*qglGetTexGeniv)( GLenum, GLenum, GLint * );
void (*qglGetTexImage)( GLenum, GLint, GLenum, GLenum, GLvoid * );
void (*qglGetTexLevelParameterfv)( GLenum, GLint, GLenum, GLfloat * );
void (*qglGetTexLevelParameteriv)( GLenum, GLint, GLenum, GLint * );
void (*qglGetTexParameterfv)( GLenum, GLenum, GLfloat * );
void (*qglGetTexParameteriv)( GLenum, GLenum, GLint * );
void (*qglHint)( GLenum, GLenum );
void (*qglIndexMask)( GLuint );
void (*qglIndexPointer)( GLenum, GLsizei, const GLvoid * );
void (*qglIndexd)( GLdouble );
void (*qglIndexdv)( const GLdouble * );
void (*qglIndexf)( GLfloat );
void (*qglIndexfv)( const GLfloat * );
void (*qglIndexi)( GLint );
void (*qglIndexiv)( const GLint * );
void (*qglIndexs)( GLshort );
void (*qglIndexsv)( const GLshort * );
void (*qglIndexub)( GLubyte );
void (*qglIndexubv)( const GLubyte * );
void (*qglInitNames)( void );
void (*qglInterleavedArrays)( GLenum, GLsizei, const GLvoid * );
GLboolean (*qglIsEnabled)( GLenum );
GLboolean (*qglIsList)( GLuint );
GLboolean (*qglIsTexture)( GLuint );
void (*qglLightModelf)( GLenum, GLfloat );
void (*qglLightModelfv)( GLenum, const GLfloat * );
void (*qglLightModeli)( GLenum, GLint );
void (*qglLightModeliv)( GLenum, const GLint * );
void (*qglLightf)( GLenum, GLenum, GLfloat );
void (*qglLightfv)( GLenum, GLenum, const GLfloat * );
void (*qglLighti)( GLenum, GLenum, GLint );
void (*qglLightiv)( GLenum, GLenum, const GLint * );
void (*qglLineStipple)( GLint, GLushort );
void (*qglLineWidth)( GLfloat );
void (*qglListBase)( GLuint );
void (*qglLoadIdentity)( void );
void (*qglLoadMatrixd)( const GLdouble * );
void (*qglLoadMatrixf)( const GLfloat * );
void (*qglLoadName)( GLuint );
void (*qglLogicOp)( GLenum );
void (*qglMap1d)( GLenum, GLdouble, GLdouble, GLint, GLint, const GLdouble * );
void (*qglMap1f)( GLenum, GLfloat, GLfloat, GLint, GLint, const GLfloat * );
void (*qglMap2d)( GLenum, GLdouble, GLdouble, GLint, GLint, GLdouble, GLdouble, GLint, GLint, const GLdouble * );
void (*qglMap2f)( GLenum, GLfloat, GLfloat, GLint, GLint, GLfloat, GLfloat, GLint, GLint, const GLfloat * );
void (*qglMapGrid1d)( GLint, GLdouble, GLdouble );
void (*qglMapGrid1f)( GLint, GLfloat, GLfloat );
void (*qglMapGrid2d)( GLint, GLdouble, GLdouble, GLint, GLdouble, GLdouble );
void (*qglMapGrid2f)( GLint, GLfloat, GLfloat, GLint, GLfloat, GLfloat );
void (*qglMaterialf)( GLenum, GLenum, GLfloat );
void (*qglMaterialfv)( GLenum, GLenum, const GLfloat * );
void (*qglMateriali)( GLenum, GLenum, GLint );
void (*qglMaterialiv)( GLenum, GLenum, const GLint * );
void (*qglMatrixMode)( GLenum );
void (*qglMultMatrixd)( const GLdouble * );
void (*qglMultMatrixf)( const GLfloat * );
void (*qglNewList)( GLuint, GLenum );
void (*qglNormal3b)( GLbyte, GLbyte, GLbyte );
void (*qglNormal3bv)( const GLbyte * );
void (*qglNormal3d)( GLdouble, GLdouble, GLdouble );
void (*qglNormal3dv)( const GLdouble * );
void (*qglNormal3f)( GLfloat, GLfloat, GLfloat );
void (*qglNormal3fv)( const GLfloat * );
void (*qglNormal3i)( GLint, GLint, GLint );
void (*qglNormal3iv)( const GLint * );
void (*qglNormal3s)( GLshort, GLshort, GLshort );
void (*qglNormal3sv)( const GLshort * );
void (*qglNormalPointer)( GLenum, GLsizei, const GLvoid * );
void (*qglOrtho)( GLdouble, GLdouble, GLdouble, GLdouble, GLdouble, GLdouble );
void (*qglPassThrough)( GLfloat );
void (*qglPixelMapfv)( GLenum, GLsizei, const GLfloat * );
void (*qglPixelMapuiv)( GLenum, GLsizei, const GLuint * );
void (*qglPixelMapusv)( GLenum, GLsizei, const GLushort * );
void (*qglPixelStoref)( GLenum, GLfloat );
void (*qglPixelStorei)( GLenum, GLint );
void (*qglPixelTransferf)( GLenum, GLfloat );
void (*qglPixelTransferi)( GLenum, GLint );
void (*qglPixelZoom)( GLfloat, GLfloat );
void (*qglPointSize)( GLfloat );
void (*qglPolygonMode)( GLenum, GLenum );
void (*qglPolygonOffset)( GLfloat, GLfloat );
void (*qglPolygonStipple)( const GLubyte * );
void (*qglPopAttrib)( void );
void (*qglPopClientAttrib)( void );
void (*qglPopMatrix)( void );
void (*qglPopName)( void );
void (*qglPrioritizeTextures)( GLsizei, const GLuint *, const GLclampf * );
void (*qglPushAttrib)( GLbitfield );
void (*qglPushClientAttrib)( GLbitfield );
void (*qglPushMatrix)( void );
void (*qglPushName)( GLuint );
void (*qglRasterPos2d)( GLdouble, GLdouble );
void (*qglRasterPos2dv)( const GLdouble * );
void (*qglRasterPos2f)( GLfloat, GLfloat );
void (*qglRasterPos2fv)( const GLfloat * );
void (*qglRasterPos2i)( GLint, GLint );
void (*qglRasterPos2iv)( const GLint * );
void (*qglRasterPos2s)( GLshort, GLshort );
void (*qglRasterPos2sv)( const GLshort * );
void (*qglRasterPos3d)( GLdouble, GLdouble, GLdouble );
void (*qglRasterPos3dv)( const GLdouble * );
void (*qglRasterPos3f)( GLfloat, GLfloat, GLfloat );
void (*qglRasterPos3fv)( const GLfloat * );
void (*qglRasterPos3i)( GLint, GLint, GLint );
void (*qglRasterPos3iv)( const GLint * );
void (*qglRasterPos3s)( GLshort, GLshort, GLshort );
void (*qglRasterPos3sv)( const GLshort * );
void (*qglRasterPos4d)( GLdouble, GLdouble, GLdouble, GLdouble );
void (*qglRasterPos4dv)( const GLdouble * );
void (*qglRasterPos4f)( GLfloat, GLfloat, GLfloat, GLfloat );
void (*qglRasterPos4fv)( const GLfloat * );
void (*qglRasterPos4i)( GLint, GLint, GLint, GLint );
void (*qglRasterPos4iv)( const GLint * );
void (*qglRasterPos4s)( GLshort, GLshort, GLshort, GLshort );
void (*qglRasterPos4sv)( const GLshort * );
void (*qglReadBuffer)( GLenum );
void (*qglReadPixels)( GLint, GLint, GLsizei, GLsizei, GLenum, GLenum, GLvoid * );
void (*qglRectd)( GLdouble, GLdouble, GLdouble, GLdouble );
void (*qglRectdv)( const GLdouble *, const GLdouble * );
void (*qglRectf)( GLfloat, GLfloat, GLfloat, GLfloat );
void (*qglRectfv)( const GLfloat *, const GLfloat * );
void (*qglRecti)( GLint, GLint, GLint, GLint );
void (*qglRectiv)( const GLint *, const GLint * );
void (*qglRects)( GLshort, GLshort, GLshort, GLshort );
void (*qglRectsv)( const GLshort *, const GLshort * );
GLint (*qglRenderMode)( GLenum );
void (*qglRotated)( GLdouble, GLdouble, GLdouble, GLdouble );
void (*qglRotatef)( GLfloat, GLfloat, GLfloat, GLfloat );
void (*qglScaled)( GLdouble, GLdouble, GLdouble );
void (*qglScalef)( GLfloat, GLfloat, GLfloat );
void (*qglScissor)( GLint, GLint, GLsizei, GLsizei );
void (*qglSelectBuffer)( GLsizei, GLuint * );
void (*qglShadeModel)( GLenum );
void (*qglStencilFunc)( GLenum, GLint, GLuint );
void (*qglStencilMask)( GLuint );
void (*qglStencilOp)( GLenum, GLenum, GLenum );
void (*qglTexCoord1d)( GLdouble );
void (*qglTexCoord1dv)( const GLdouble * );
void (*qglTexCoord1f)( GLfloat );
void (*qglTexCoord1fv)( const GLfloat * );
void (*qglTexCoord1i)( GLint );
void (*qglTexCoord1iv)( const GLint * );
void (*qglTexCoord1s)( GLshort );
void (*qglTexCoord1sv)( const GLshort * );
void (*qglTexCoord2d)( GLdouble, GLdouble );
void (*qglTexCoord2dv)( const GLdouble * );
void (*qglTexCoord2f)( GLfloat, GLfloat );
void (*qglTexCoord2fv)( const GLfloat * );
void (*qglTexCoord2i)( GLint, GLint );
void (*qglTexCoord2iv)( const GLint * );
void (*qglTexCoord2s)( GLshort, GLshort );
void (*qglTexCoord2sv)( const GLshort * );
void (*qglTexCoord3d)( GLdouble, GLdouble, GLdouble );
void (*qglTexCoord3dv)( const GLdouble * );
void (*qglTexCoord3f)( GLfloat, GLfloat, GLfloat );
void (*qglTexCoord3fv)( const GLfloat * );
void (*qglTexCoord3i)( GLint, GLint, GLint );
void (*qglTexCoord3iv)( const GLint * );
void (*qglTexCoord3s)( GLshort, GLshort, GLshort );
void (*qglTexCoord3sv)( const GLshort * );
void (*qglTexCoord4d)( GLdouble, GLdouble, GLdouble, GLdouble );
void (*qglTexCoord4dv)( const GLdouble * );
void (*qglTexCoord4f)( GLfloat, GLfloat, GLfloat, GLfloat );
void (*qglTexCoord4fv)( const GLfloat * );
void (*qglTexCoord4i)( GLint, GLint, GLint, GLint );
void (*qglTexCoord4iv)( const GLint * );
void (*qglTexCoord4s)( GLshort, GLshort, GLshort, GLshort );
void (*qglTexCoord4sv)( const GLshort * );
void (*qglTexCoordPointer)( GLint, GLenum, GLsizei, const GLvoid * );
void (*qglTexEnvf)( GLenum, GLenum, GLfloat );
void (*qglTexEnvfv)( GLenum, GLenum, const GLfloat * );
void (*qglTexEnvi)( GLenum, GLenum, GLint );
void (*qglTexEnviv)( GLenum, GLenum, const GLint * );
void (*qglTexGend)( GLenum, GLenum, GLdouble );
void (*qglTexGendv)( GLenum, GLenum, const GLdouble * );
void (*qglTexGenf)( GLenum, GLenum, GLfloat );
void (*qglTexGenfv)( GLenum, GLenum, const GLfloat * );
void (*qglTexGeni)( GLenum, GLenum, GLint );
void (*qglTexGeniv)( GLenum, GLenum, const GLint * );
void (*qglTexImage1D)( GLenum, GLint, GLint, GLsizei, GLint, GLenum, GLenum, const GLvoid * );
void (*qglTexImage2D)( GLenum, GLint, GLint, GLsizei, GLsizei, GLint, GLenum, GLenum, const GLvoid * );
void (*qglTexParameterf)( GLenum, GLenum, GLfloat );
void (*qglTexParameterfv)( GLenum, GLenum, const GLfloat * );
void (*qglTexParameteri)( GLenum, GLenum, GLint );
void (*qglTexParameteriv)( GLenum, GLenum, const GLint * );
void (*qglTexSubImage1D)( GLenum, GLint, GLint, GLsizei, GLenum, GLenum, const GLvoid * );
void (*qglTexSubImage2D)( GLenum, GLint, GLint, GLint, GLsizei, GLsizei, GLenum, GLenum, const GLvoid * );
void (*qglTranslated)( GLdouble, GLdouble, GLdouble );
void (*qglTranslatef)( GLfloat, GLfloat, GLfloat );
void (*qglVertex2d)( GLdouble, GLdouble );
void (*qglVertex2dv)( const GLdouble * );
void (*qglVertex2f)( GLfloat, GLfloat );
void (*qglVertex2fv)( const GLfloat * );
void (*qglVertex2i)( GLint, GLint );
void (*qglVertex2iv)( const GLint * );
void (*qglVertex2s)( GLshort, GLshort );
void (*qglVertex2sv)( const GLshort * );
void (*qglVertex3d)( GLdouble, GLdouble, GLdouble );
void (*qglVertex3dv)( const GLdouble * );
void (*qglVertex3f)( GLfloat, GLfloat, GLfloat );
void (*qglVertex3fv)( const GLfloat * );
void (*qglVertex3i)( GLint, GLint, GLint );
void (*qglVertex3iv)( const GLint * );
void (*qglVertex3s)( GLshort, GLshort, GLshort );
void (*qglVertex3sv)( const GLshort * );
void (*qglVertex4d)( GLdouble, GLdouble, GLdouble, GLdouble );
void (*qglVertex4dv)( const GLdouble * );
void (*qglVertex4f)( GLfloat, GLfloat, GLfloat, GLfloat );
void (*qglVertex4fv)( const GLfloat * );
void (*qglVertex4i)( GLint, GLint, GLint, GLint );
void (*qglVertex4iv)( const GLint * );
void (*qglVertex4s)( GLshort, GLshort, GLshort, GLshort );
void (*qglVertex4sv)( const GLshort * );
void (*qglVertexPointer)( GLint, GLenum, GLsizei, const GLvoid * );
void (*qglViewport)( GLint, GLint, GLsizei, GLsizei );

GLuint (*qglCreateShader)( GLenum );
void (*qglDeleteShader)( GLuint );
void (*qglShaderSource)( GLuint, GLsizei, const GLchar **, const GLint * );
void (*qglGetProgramiv)( GLuint, GLenum, GLint * );
void (*qglGetProgramInfoLog)( GLuint, GLsizei, GLsizei *, GLchar * );
void (*qglAttachShader)( GLuint, GLuint );
void (*qglLinkProgram)( GLuint );
GLuint (*qglCreateProgram)( void );
void (*qglDeleteProgram)( GLuint );
void (*qglUseProgram)( GLuint );
void (*qglCompileShader)( GLuint );
void (*qglGetShaderiv)( GLuint, GLenum, GLint * );
void (*qglGetShaderInfoLog)( GLuint, GLsizei, GLsizei *, GLchar * );
GLint (*qglGetUniformLocation)( GLuint, const GLchar * );
void (*qglUniform1ui)( GLint, GLuint );
void (*qglLockArraysEXT)( int, int );
void (*qglUnlockArraysEXT)( void );

GLboolean (*qglIsRenderbufferEXT)( GLuint );
void (*qglBindRenderbufferEXT)( GLenum, GLuint );
void (*qglDeleteRenderbuffersEXT)( GLsizei, const GLuint * );
void (*qglGenRenderbuffersEXT)( GLsizei, GLuint * );
void (*qglRenderbufferStorageEXT)( GLenum, GLenum, GLsizei, GLsizei );
void (*qglGetRenderbufferParameterivEXT)( GLenum, GLenum, GLint * );
void (*qglBindFramebufferEXT)( GLenum, GLuint );
void (*qglDeleteFramebuffersEXT)( GLsizei, const GLuint * );
void (*qglGenFramebuffersEXT)( GLsizei, GLuint * );
GLenum (*qglCheckFramebufferStatusEXT)( GLenum );
void (*qglFramebufferTexture2DEXT)( GLenum, GLenum, GLenum, GLuint, GLint );
void (*qglFramebufferRenderbufferEXT)( GLenum, GLenum, GLenum, GLuint );
void (*qglBlitFramebufferEXT)( GLint, GLint, GLint, GLint, GLint, GLint, GLint, GLint, GLbitfield, GLenum );
void (*qglRenderbufferStorageMultisampleEXT)( GLenum, GLsizei, GLenum, GLsizei, GLsizei );
void (*qglPointParameterfEXT)( GLenum, GLfloat );
void (*qglPointParameterfvEXT)( GLenum, const GLfloat * );
void (*qglColorTableEXT)( int, int, int, int, int, const void * );
void (*qglSelectTextureSGIS)( GLenum );
void (*qglMTexCoord2fSGIS)( GLenum, GLfloat, GLfloat );

void (*dllAccum)( GLenum, GLfloat );
void (*dllAlphaFunc)( GLenum, GLclampf );
GLboolean (*dllAreTexturesResident)( GLsizei, const GLuint *, GLboolean * );
void (*dllArrayElement)( GLint );
void (*dllBegin)( GLenum );
void (*dllBindTexture)( GLenum, GLuint );
void (*dllBitmap)( GLsizei, GLsizei, GLfloat, GLfloat, GLfloat, GLfloat, const GLubyte * );
void (*dllBlendFunc)( GLenum, GLenum );
void (*dllCallList)( GLuint );
void (*dllCallLists)( GLsizei, GLenum, const GLvoid * );
void (*dllClear)( GLbitfield );
void (*dllClearAccum)( GLfloat, GLfloat, GLfloat, GLfloat );
void (*dllClearColor)( GLclampf, GLclampf, GLclampf, GLclampf );
void (*dllClearDepth)( GLclampd );
void (*dllClearIndex)( GLfloat );
void (*dllClearStencil)( GLint );
void (*dllClipPlane)( GLenum, const GLdouble * );
void (*dllColor3b)( GLbyte, GLbyte, GLbyte );
void (*dllColor3bv)( const GLbyte * );
void (*dllColor3d)( GLdouble, GLdouble, GLdouble );
void (*dllColor3dv)( const GLdouble * );
void (*dllColor3f)( GLfloat, GLfloat, GLfloat );
void (*dllColor3fv)( const GLfloat * );
void (*dllColor3i)( GLint, GLint, GLint );
void (*dllColor3iv)( const GLint * );
void (*dllColor3s)( GLshort, GLshort, GLshort );
void (*dllColor3sv)( const GLshort * );
void (*dllColor3ub)( GLubyte, GLubyte, GLubyte );
void (*dllColor3ubv)( const GLubyte * );
void (*dllColor3ui)( GLuint, GLuint, GLuint );
void (*dllColor3uiv)( const GLuint * );
void (*dllColor3us)( GLushort, GLushort, GLushort );
void (*dllColor3usv)( const GLushort * );
void (*dllColor4b)( GLbyte, GLbyte, GLbyte, GLbyte );
void (*dllColor4bv)( const GLbyte * );
void (*dllColor4d)( GLdouble, GLdouble, GLdouble, GLdouble );
void (*dllColor4dv)( const GLdouble * );
void (*dllColor4f)( GLfloat, GLfloat, GLfloat, GLfloat );
void (*dllColor4fv)( const GLfloat * );
void (*dllColor4i)( GLint, GLint, GLint, GLint );
void (*dllColor4iv)( const GLint * );
void (*dllColor4s)( GLshort, GLshort, GLshort, GLshort );
void (*dllColor4sv)( const GLshort * );
void (*dllColor4ub)( GLubyte, GLubyte, GLubyte, GLubyte );
void (*dllColor4ubv)( const GLubyte * );
void (*dllColor4ui)( GLuint, GLuint, GLuint, GLuint );
void (*dllColor4uiv)( const GLuint * );
void (*dllColor4us)( GLushort, GLushort, GLushort, GLushort );
void (*dllColor4usv)( const GLushort * );
void (*dllColorMask)( GLboolean, GLboolean, GLboolean, GLboolean );
void (*dllColorMaterial)( GLenum, GLenum );
void (*dllColorPointer)( GLint, GLenum, GLsizei, const GLvoid * );
void (*dllCopyPixels)( GLint, GLint, GLsizei, GLsizei, GLenum );
void (*dllCopyTexImage1D)( GLenum, GLint, GLenum, GLint, GLint, GLsizei, GLint );
void (*dllCopyTexImage2D)( GLenum, GLint, GLenum, GLint, GLint, GLsizei, GLsizei, GLint );
void (*dllCopyTexSubImage1D)( GLenum, GLint, GLint, GLint, GLint, GLsizei );
void (*dllCopyTexSubImage2D)( GLenum, GLint, GLint, GLint, GLint, GLint, GLsizei, GLsizei );
void (*dllCullFace)( GLenum );
void (*dllDeleteLists)( GLuint, GLsizei );
void (*dllDeleteTextures)( GLsizei, const GLuint * );
void (*dllDepthFunc)( GLenum );
void (*dllDepthMask)( GLboolean );
void (*dllDepthRange)( GLclampd, GLclampd );
void (*dllDisable)( GLenum );
void (*dllDisableClientState)( GLenum );
void (*dllDrawArrays)( GLenum, GLint, GLsizei );
void (*dllDrawBuffer)( GLenum );
void (*dllDrawElements)( GLenum, GLsizei, GLenum, const GLvoid * );
void (*dllDrawPixels)( GLsizei, GLsizei, GLenum, GLenum, const GLvoid * );
void (*dllEdgeFlag)( GLboolean );
void (*dllEdgeFlagPointer)( GLsizei, const GLvoid * );
void (*dllEdgeFlagv)( const GLboolean * );
void (*dllEnable)( GLenum );
void (*dllEnableClientState)( GLenum );
void (*dllEnd)( void );
void (*dllEndList)( void );
void (*dllEvalCoord1d)( GLdouble );
void (*dllEvalCoord1dv)( const GLdouble * );
void (*dllEvalCoord1f)( GLfloat );
void (*dllEvalCoord1fv)( const GLfloat * );
void (*dllEvalCoord2d)( GLdouble, GLdouble );
void (*dllEvalCoord2dv)( const GLdouble * );
void (*dllEvalCoord2f)( GLfloat, GLfloat );
void (*dllEvalCoord2fv)( const GLfloat * );
void (*dllEvalMesh1)( GLenum, GLint, GLint );
void (*dllEvalMesh2)( GLenum, GLint, GLint, GLint, GLint );
void (*dllEvalPoint1)( GLint );
void (*dllEvalPoint2)( GLint, GLint );
void (*dllFeedbackBuffer)( GLsizei, GLenum, GLfloat * );
void (*dllFinish)( void );
void (*dllFlush)( void );
void (*dllFogf)( GLenum, GLfloat );
void (*dllFogfv)( GLenum, const GLfloat * );
void (*dllFogi)( GLenum, GLint );
void (*dllFogiv)( GLenum, const GLint * );
void (*dllFrontFace)( GLenum );
void (*dllFrustum)( GLdouble, GLdouble, GLdouble, GLdouble, GLdouble, GLdouble );
GLuint (*dllGenLists)( GLsizei );
void (*dllGenTextures)( GLsizei, GLuint * );
void (*dllGetBooleanv)( GLenum, GLboolean * );
void (*dllGetClipPlane)( GLenum, GLdouble * );
void (*dllGetDoublev)( GLenum, GLdouble * );
GLenum (*dllGetError)( void );
void (*dllGetFloatv)( GLenum, GLfloat * );
void (*dllGetIntegerv)( GLenum, GLint * );
void (*dllGetLightfv)( GLenum, GLenum, GLfloat * );
void (*dllGetLightiv)( GLenum, GLenum, GLint * );
void (*dllGetMapdv)( GLenum, GLenum, GLdouble * );
void (*dllGetMapfv)( GLenum, GLenum, GLfloat * );
void (*dllGetMapiv)( GLenum, GLenum, GLint * );
void (*dllGetMaterialfv)( GLenum, GLenum, GLfloat * );
void (*dllGetMaterialiv)( GLenum, GLenum, GLint * );
void (*dllGetPixelMapfv)( GLenum, GLfloat * );
void (*dllGetPixelMapuiv)( GLenum, GLuint * );
void (*dllGetPixelMapusv)( GLenum, GLushort * );
void (*dllGetPointerv)( GLenum, GLvoid ** );
void (*dllGetPolygonStipple)( GLubyte * );
const GLubyte *(*dllGetString)( GLenum );
void (*dllGetTexEnvfv)( GLenum, GLenum, GLfloat * );
void (*dllGetTexEnviv)( GLenum, GLenum, GLint * );
void (*dllGetTexGendv)( GLenum, GLenum, GLdouble * );
void (*dllGetTexGenfv)( GLenum, GLenum, GLfloat * );
void (*dllGetTexGeniv)( GLenum, GLenum, GLint * );
void (*dllGetTexImage)( GLenum, GLint, GLenum, GLenum, GLvoid * );
void (*dllGetTexLevelParameterfv)( GLenum, GLint, GLenum, GLfloat * );
void (*dllGetTexLevelParameteriv)( GLenum, GLint, GLenum, GLint * );
void (*dllGetTexParameterfv)( GLenum, GLenum, GLfloat * );
void (*dllGetTexParameteriv)( GLenum, GLenum, GLint * );
void (*dllHint)( GLenum, GLenum );
void (*dllIndexMask)( GLuint );
void (*dllIndexPointer)( GLenum, GLsizei, const GLvoid * );
void (*dllIndexd)( GLdouble );
void (*dllIndexdv)( const GLdouble * );
void (*dllIndexf)( GLfloat );
void (*dllIndexfv)( const GLfloat * );
void (*dllIndexi)( GLint );
void (*dllIndexiv)( const GLint * );
void (*dllIndexs)( GLshort );
void (*dllIndexsv)( const GLshort * );
void (*dllIndexub)( GLubyte );
void (*dllIndexubv)( const GLubyte * );
void (*dllInitNames)( void );
void (*dllInterleavedArrays)( GLenum, GLsizei, const GLvoid * );
GLboolean (*dllIsEnabled)( GLenum );
GLboolean (*dllIsList)( GLuint );
GLboolean (*dllIsTexture)( GLuint );
void (*dllLightModelf)( GLenum, GLfloat );
void (*dllLightModelfv)( GLenum, const GLfloat * );
void (*dllLightModeli)( GLenum, GLint );
void (*dllLightModeliv)( GLenum, const GLint * );
void (*dllLightf)( GLenum, GLenum, GLfloat );
void (*dllLightfv)( GLenum, GLenum, const GLfloat * );
void (*dllLighti)( GLenum, GLenum, GLint );
void (*dllLightiv)( GLenum, GLenum, const GLint * );
void (*dllLineStipple)( GLint, GLushort );
void (*dllLineWidth)( GLfloat );
void (*dllListBase)( GLuint );
void (*dllLoadIdentity)( void );
void (*dllLoadMatrixd)( const GLdouble * );
void (*dllLoadMatrixf)( const GLfloat * );
void (*dllLoadName)( GLuint );
void (*dllLogicOp)( GLenum );
void (*dllMap1d)( GLenum, GLdouble, GLdouble, GLint, GLint, const GLdouble * );
void (*dllMap1f)( GLenum, GLfloat, GLfloat, GLint, GLint, const GLfloat * );
void (*dllMap2d)( GLenum, GLdouble, GLdouble, GLint, GLint, GLdouble, GLdouble, GLint, GLint, const GLdouble * );
void (*dllMap2f)( GLenum, GLfloat, GLfloat, GLint, GLint, GLfloat, GLfloat, GLint, GLint, const GLfloat * );
void (*dllMapGrid1d)( GLint, GLdouble, GLdouble );
void (*dllMapGrid1f)( GLint, GLfloat, GLfloat );
void (*dllMapGrid2d)( GLint, GLdouble, GLdouble, GLint, GLdouble, GLdouble );
void (*dllMapGrid2f)( GLint, GLfloat, GLfloat, GLint, GLfloat, GLfloat );
void (*dllMaterialf)( GLenum, GLenum, GLfloat );
void (*dllMaterialfv)( GLenum, GLenum, const GLfloat * );
void (*dllMateriali)( GLenum, GLenum, GLint );
void (*dllMaterialiv)( GLenum, GLenum, const GLint * );
void (*dllMatrixMode)( GLenum );
void (*dllMultMatrixd)( const GLdouble * );
void (*dllMultMatrixf)( const GLfloat * );
void (*dllNewList)( GLuint, GLenum );
void (*dllNormal3b)( GLbyte, GLbyte, GLbyte );
void (*dllNormal3bv)( const GLbyte * );
void (*dllNormal3d)( GLdouble, GLdouble, GLdouble );
void (*dllNormal3dv)( const GLdouble * );
void (*dllNormal3f)( GLfloat, GLfloat, GLfloat );
void (*dllNormal3fv)( const GLfloat * );
void (*dllNormal3i)( GLint, GLint, GLint );
void (*dllNormal3iv)( const GLint * );
void (*dllNormal3s)( GLshort, GLshort, GLshort );
void (*dllNormal3sv)( const GLshort * );
void (*dllNormalPointer)( GLenum, GLsizei, const GLvoid * );
void (*dllOrtho)( GLdouble, GLdouble, GLdouble, GLdouble, GLdouble, GLdouble );
void (*dllPassThrough)( GLfloat );
void (*dllPixelMapfv)( GLenum, GLsizei, const GLfloat * );
void (*dllPixelMapuiv)( GLenum, GLsizei, const GLuint * );
void (*dllPixelMapusv)( GLenum, GLsizei, const GLushort * );
void (*dllPixelStoref)( GLenum, GLfloat );
void (*dllPixelStorei)( GLenum, GLint );
void (*dllPixelTransferf)( GLenum, GLfloat );
void (*dllPixelTransferi)( GLenum, GLint );
void (*dllPixelZoom)( GLfloat, GLfloat );
void (*dllPointSize)( GLfloat );
void (*dllPolygonMode)( GLenum, GLenum );
void (*dllPolygonOffset)( GLfloat, GLfloat );
void (*dllPolygonStipple)( const GLubyte * );
void (*dllPopAttrib)( void );
void (*dllPopClientAttrib)( void );
void (*dllPopMatrix)( void );
void (*dllPopName)( void );
void (*dllPrioritizeTextures)( GLsizei, const GLuint *, const GLclampf * );
void (*dllPushAttrib)( GLbitfield );
void (*dllPushClientAttrib)( GLbitfield );
void (*dllPushMatrix)( void );
void (*dllPushName)( GLuint );
void (*dllRasterPos2d)( GLdouble, GLdouble );
void (*dllRasterPos2dv)( const GLdouble * );
void (*dllRasterPos2f)( GLfloat, GLfloat );
void (*dllRasterPos2fv)( const GLfloat * );
void (*dllRasterPos2i)( GLint, GLint );
void (*dllRasterPos2iv)( const GLint * );
void (*dllRasterPos2s)( GLshort, GLshort );
void (*dllRasterPos2sv)( const GLshort * );
void (*dllRasterPos3d)( GLdouble, GLdouble, GLdouble );
void (*dllRasterPos3dv)( const GLdouble * );
void (*dllRasterPos3f)( GLfloat, GLfloat, GLfloat );
void (*dllRasterPos3fv)( const GLfloat * );
void (*dllRasterPos3i)( GLint, GLint, GLint );
void (*dllRasterPos3iv)( const GLint * );
void (*dllRasterPos3s)( GLshort, GLshort, GLshort );
void (*dllRasterPos3sv)( const GLshort * );
void (*dllRasterPos4d)( GLdouble, GLdouble, GLdouble, GLdouble );
void (*dllRasterPos4dv)( const GLdouble * );
void (*dllRasterPos4f)( GLfloat, GLfloat, GLfloat, GLfloat );
void (*dllRasterPos4fv)( const GLfloat * );
void (*dllRasterPos4i)( GLint, GLint, GLint, GLint );
void (*dllRasterPos4iv)( const GLint * );
void (*dllRasterPos4s)( GLshort, GLshort, GLshort, GLshort );
void (*dllRasterPos4sv)( const GLshort * );
void (*dllReadBuffer)( GLenum );
void (*dllReadPixels)( GLint, GLint, GLsizei, GLsizei, GLenum, GLenum, GLvoid * );
void (*dllRectd)( GLdouble, GLdouble, GLdouble, GLdouble );
void (*dllRectdv)( const GLdouble *, const GLdouble * );
void (*dllRectf)( GLfloat, GLfloat, GLfloat, GLfloat );
void (*dllRectfv)( const GLfloat *, const GLfloat * );
void (*dllRecti)( GLint, GLint, GLint, GLint );
void (*dllRectiv)( const GLint *, const GLint * );
void (*dllRects)( GLshort, GLshort, GLshort, GLshort );
void (*dllRectsv)( const GLshort *, const GLshort * );
GLint (*dllRenderMode)( GLenum );
void (*dllRotated)( GLdouble, GLdouble, GLdouble, GLdouble );
void (*dllRotatef)( GLfloat, GLfloat, GLfloat, GLfloat );
void (*dllScaled)( GLdouble, GLdouble, GLdouble );
void (*dllScalef)( GLfloat, GLfloat, GLfloat );
void (*dllScissor)( GLint, GLint, GLsizei, GLsizei );
void (*dllSelectBuffer)( GLsizei, GLuint * );
void (*dllShadeModel)( GLenum );
void (*dllStencilFunc)( GLenum, GLint, GLuint );
void (*dllStencilMask)( GLuint );
void (*dllStencilOp)( GLenum, GLenum, GLenum );
void (*dllTexCoord1d)( GLdouble );
void (*dllTexCoord1dv)( const GLdouble * );
void (*dllTexCoord1f)( GLfloat );
void (*dllTexCoord1fv)( const GLfloat * );
void (*dllTexCoord1i)( GLint );
void (*dllTexCoord1iv)( const GLint * );
void (*dllTexCoord1s)( GLshort );
void (*dllTexCoord1sv)( const GLshort * );
void (*dllTexCoord2d)( GLdouble, GLdouble );
void (*dllTexCoord2dv)( const GLdouble * );
void (*dllTexCoord2f)( GLfloat, GLfloat );
void (*dllTexCoord2fv)( const GLfloat * );
void (*dllTexCoord2i)( GLint, GLint );
void (*dllTexCoord2iv)( const GLint * );
void (*dllTexCoord2s)( GLshort, GLshort );
void (*dllTexCoord2sv)( const GLshort * );
void (*dllTexCoord3d)( GLdouble, GLdouble, GLdouble );
void (*dllTexCoord3dv)( const GLdouble * );
void (*dllTexCoord3f)( GLfloat, GLfloat, GLfloat );
void (*dllTexCoord3fv)( const GLfloat * );
void (*dllTexCoord3i)( GLint, GLint, GLint );
void (*dllTexCoord3iv)( const GLint * );
void (*dllTexCoord3s)( GLshort, GLshort, GLshort );
void (*dllTexCoord3sv)( const GLshort * );
void (*dllTexCoord4d)( GLdouble, GLdouble, GLdouble, GLdouble );
void (*dllTexCoord4dv)( const GLdouble * );
void (*dllTexCoord4f)( GLfloat, GLfloat, GLfloat, GLfloat );
void (*dllTexCoord4fv)( const GLfloat * );
void (*dllTexCoord4i)( GLint, GLint, GLint, GLint );
void (*dllTexCoord4iv)( const GLint * );
void (*dllTexCoord4s)( GLshort, GLshort, GLshort, GLshort );
void (*dllTexCoord4sv)( const GLshort * );
void (*dllTexCoordPointer)( GLint, GLenum, GLsizei, const GLvoid * );
void (*dllTexEnvf)( GLenum, GLenum, GLfloat );
void (*dllTexEnvfv)( GLenum, GLenum, const GLfloat * );
void (*dllTexEnvi)( GLenum, GLenum, GLint );
void (*dllTexEnviv)( GLenum, GLenum, const GLint * );
void (*dllTexGend)( GLenum, GLenum, GLdouble );
void (*dllTexGendv)( GLenum, GLenum, const GLdouble * );
void (*dllTexGenf)( GLenum, GLenum, GLfloat );
void (*dllTexGenfv)( GLenum, GLenum, const GLfloat * );
void (*dllTexGeni)( GLenum, GLenum, GLint );
void (*dllTexGeniv)( GLenum, GLenum, const GLint * );
void (*dllTexImage1D)( GLenum, GLint, GLint, GLsizei, GLint, GLenum, GLenum, const GLvoid * );
void (*dllTexImage2D)( GLenum, GLint, GLint, GLsizei, GLsizei, GLint, GLenum, GLenum, const GLvoid * );
void (*dllTexParameterf)( GLenum, GLenum, GLfloat );
void (*dllTexParameterfv)( GLenum, GLenum, const GLfloat * );
void (*dllTexParameteri)( GLenum, GLenum, GLint );
void (*dllTexParameteriv)( GLenum, GLenum, const GLint * );
void (*dllTexSubImage1D)( GLenum, GLint, GLint, GLsizei, GLenum, GLenum, const GLvoid * );
void (*dllTexSubImage2D)( GLenum, GLint, GLint, GLint, GLsizei, GLsizei, GLenum, GLenum, const GLvoid * );
void (*dllTranslated)( GLdouble, GLdouble, GLdouble );
void (*dllTranslatef)( GLfloat, GLfloat, GLfloat );
void (*dllVertex2d)( GLdouble, GLdouble );
void (*dllVertex2dv)( const GLdouble * );
void (*dllVertex2f)( GLfloat, GLfloat );
void (*dllVertex2fv)( const GLfloat * );
void (*dllVertex2i)( GLint, GLint );
void (*dllVertex2iv)( const GLint * );
void (*dllVertex2s)( GLshort, GLshort );
void (*dllVertex2sv)( const GLshort * );
void (*dllVertex3d)( GLdouble, GLdouble, GLdouble );
void (*dllVertex3dv)( const GLdouble * );
void (*dllVertex3f)( GLfloat, GLfloat, GLfloat );
void (*dllVertex3fv)( const GLfloat * );
void (*dllVertex3i)( GLint, GLint, GLint );
void (*dllVertex3iv)( const GLint * );
void (*dllVertex3s)( GLshort, GLshort, GLshort );
void (*dllVertex3sv)( const GLshort * );
void (*dllVertex4d)( GLdouble, GLdouble, GLdouble, GLdouble );
void (*dllVertex4dv)( const GLdouble * );
void (*dllVertex4f)( GLfloat, GLfloat, GLfloat, GLfloat );
void (*dllVertex4fv)( const GLfloat * );
void (*dllVertex4i)( GLint, GLint, GLint, GLint );
void (*dllVertex4iv)( const GLint * );
void (*dllVertex4s)( GLshort, GLshort, GLshort, GLshort );
void (*dllVertex4sv)( const GLshort * );
void (*dllVertexPointer)( GLint, GLenum, GLsizei, const GLvoid * );
void (*dllViewport)( GLint, GLint, GLsizei, GLsizei );

GLuint (*dllCreateShader)( GLenum );
void (*dllDeleteShader)( GLuint );
void (*dllShaderSource)( GLuint, GLsizei, const GLchar **, const GLint * );
void (*dllGetProgramiv)( GLuint, GLenum, GLint * );
void (*dllGetProgramInfoLog)( GLuint, GLsizei, GLsizei *, GLchar * );
void (*dllAttachShader)( GLuint, GLuint );
void (*dllLinkProgram)( GLuint );
GLuint (*dllCreateProgram)( void );
void (*dllDeleteProgram)( GLuint );
void (*dllUseProgram)( GLuint );
void (*dllCompileShader)( GLuint );
void (*dllGetShaderiv)( GLuint, GLenum, GLint * );
void (*dllGetShaderInfoLog)( GLuint, GLsizei, GLsizei *, GLchar * );
void (*dllGetUniformLocation)( GLuint, const GLchar * );
void (*dllUniform1ui)( GLint, GLuint );

static void logAccum( GLenum op, GLfloat value )
{
	FS_FPrintf( glw_state.log_fp, "glAccum\n" );
	dllAccum( op, value );
}

static void logAlphaFunc( GLenum func, GLclampf ref )
{
	FS_FPrintf( glw_state.log_fp, "glAlphaFunc( 0x%x, %f )\n", func, ref );
	dllAlphaFunc( func, ref );
}

static GLboolean logAreTexturesResident( GLsizei n, const GLuint *textures, GLboolean *residences )
{
	FS_FPrintf( glw_state.log_fp, "glAreTexturesResident\n" );
	return dllAreTexturesResident( n, textures, residences );
}

static void logArrayElement( GLint i )
{
	FS_FPrintf( glw_state.log_fp, "glArrayElement\n" );
	dllArrayElement( i );
}

static void logBegin( GLenum mode )
{
	FS_FPrintf( glw_state.log_fp, "glBegin( 0x%x )\n", mode );
	dllBegin( mode );
}

static void logBindTexture( GLenum target, GLuint texture )
{
	FS_FPrintf( glw_state.log_fp, "glBindTexture( 0x%x, %u )\n", target, texture );
	dllBindTexture( target, texture );
}

static void logBitmap( GLsizei width, GLsizei height, GLfloat xorig, GLfloat yorig, GLfloat xmove, GLfloat ymove, const GLubyte *bitmap )
{
	FS_FPrintf( glw_state.log_fp, "glBitmap\n" );
	dllBitmap( width, height, xorig, yorig, xmove, ymove, bitmap );
}

static void logBlendFunc( GLenum sfactor, GLenum dfactor )
{
	FS_FPrintf( glw_state.log_fp, "glBlendFunc( 0x%x, 0x%x )\n", sfactor, dfactor );
	dllBlendFunc( sfactor, dfactor );
}

static void logCallList( GLuint list )
{
	FS_FPrintf( glw_state.log_fp, "glCallList( %u )\n", list );
	dllCallList( list );
}

static void logCallLists( GLsizei n, GLenum type, const void *lists )
{
	FS_FPrintf( glw_state.log_fp, "glCallLists\n" );
	dllCallLists( n, type, lists );
}

static void logClear( GLbitfield mask )
{
	FS_FPrintf( glw_state.log_fp, "glClear\n" );
	dllClear( mask );
}

static void logClearAccum( GLfloat red, GLfloat green, GLfloat blue, GLfloat alpha )
{
	FS_FPrintf( glw_state.log_fp, "glClearAccum\n" );
	dllClearAccum( red, green, blue, alpha );
}

static void logClearColor( GLclampf red, GLclampf green, GLclampf blue, GLclampf alpha )
{
	FS_FPrintf( glw_state.log_fp, "glClearColor\n" );
	dllClearColor( red, green, blue, alpha );
}

static void logClearDepth( GLclampd depth )
{
	FS_FPrintf( glw_state.log_fp, "glClearDepth\n" );
	dllClearDepth( depth );
}

static void logClearIndex( GLfloat c )
{
	FS_FPrintf( glw_state.log_fp, "glClearIndex\n" );
	dllClearIndex( c );
}

static void logClearStencil( GLint s )
{
	FS_FPrintf( glw_state.log_fp, "glClearStencil\n" );
	dllClearStencil( s );
}

static void logClipPlane( GLenum plane, const GLdouble *equation )
{
	FS_FPrintf( glw_state.log_fp, "glClipPlane\n" );
	dllClipPlane( plane, equation );
}

static void logColor3b( GLbyte red, GLbyte green, GLbyte blue )
{
	FS_FPrintf( glw_state.log_fp, "glColor3b\n" );
	dllColor3b( red, green, blue );
}

static void logColor3bv( const GLbyte *v )
{
	FS_FPrintf( glw_state.log_fp, "glColor3bv\n" );
	dllColor3bv( v );
}

static void logColor3d( GLdouble red, GLdouble green, GLdouble blue )
{
	FS_FPrintf( glw_state.log_fp, "glColor3d\n" );
	dllColor3d( red, green, blue );
}

static void logColor3dv( const GLdouble *v )
{
	FS_FPrintf( glw_state.log_fp, "glColor3dv\n" );
	dllColor3dv( v );
}

static void logColor3f( GLfloat red, GLfloat green, GLfloat blue )
{
	FS_FPrintf( glw_state.log_fp, "glColor3f\n" );
	dllColor3f( red, green, blue );
}

static void logColor3fv( const GLfloat *v )
{
	FS_FPrintf( glw_state.log_fp, "glColor3fv\n" );
	dllColor3fv( v );
}

static void logColor3i( GLint red, GLint green, GLint blue )
{
	FS_FPrintf( glw_state.log_fp, "glColor3i\n" );
	dllColor3i( red, green, blue );
}

static void logColor3iv( const GLint *v )
{
	FS_FPrintf( glw_state.log_fp, "glColor3iv\n" );
	dllColor3iv( v );
}

static void logColor3s( GLshort red, GLshort green, GLshort blue )
{
	FS_FPrintf( glw_state.log_fp, "glColor3s\n" );
	dllColor3s( red, green, blue );
}

static void logColor3sv( const GLshort *v )
{
	FS_FPrintf( glw_state.log_fp, "glColor3sv\n" );
	dllColor3sv( v );
}

static void logColor3ub( GLubyte red, GLubyte green, GLubyte blue )
{
	FS_FPrintf( glw_state.log_fp, "glColor3ub\n" );
	dllColor3ub( red, green, blue );
}

static void logColor3ubv( const GLubyte *v )
{
	FS_FPrintf( glw_state.log_fp, "glColor3ubv\n" );
	dllColor3ubv( v );
}

static void logColor3ui( GLuint red, GLuint green, GLuint blue )
{
	FS_FPrintf( glw_state.log_fp, "glColor3ui\n" );
	dllColor3ui( red, green, blue );
}

static void logColor3uiv( const GLuint *v )
{
	FS_FPrintf( glw_state.log_fp, "glColor3uiv\n" );
	dllColor3uiv( v );
}

static void logColor3us( GLushort red, GLushort green, GLushort blue )
{
	FS_FPrintf( glw_state.log_fp, "glColor3us\n" );
	dllColor3us( red, green, blue );
}

static void logColor3usv( const GLushort *v )
{
	FS_FPrintf( glw_state.log_fp, "glColor3usv\n" );
	dllColor3usv( v );
}

static void logColor4b( GLbyte red, GLbyte green, GLbyte blue, GLbyte alpha )
{
	FS_FPrintf( glw_state.log_fp, "glColor4b\n" );
	dllColor4b( red, green, blue, alpha );
}

static void logColor4bv( const GLbyte *v )
{
	FS_FPrintf( glw_state.log_fp, "glColor4bv\n" );
	dllColor4bv( v );
}

static void logColor4d( GLdouble red, GLdouble green, GLdouble blue, GLdouble alpha )
{
	FS_FPrintf( glw_state.log_fp, "glColor4d\n" );
	dllColor4d( red, green, blue, alpha );
}

static void logColor4dv( const GLdouble *v )
{
	FS_FPrintf( glw_state.log_fp, "glColor4dv\n" );
	dllColor4dv( v );
}

static void logColor4f( GLfloat red, GLfloat green, GLfloat blue, GLfloat alpha )
{
	FS_FPrintf( glw_state.log_fp, "glColor4f( %f,%f,%f,%f )\n", red, green, blue, alpha );
	dllColor4f( red, green, blue, alpha );
}

static void logColor4fv( const GLfloat *v )
{
	FS_FPrintf( glw_state.log_fp, "glColor4fv( %f,%f,%f,%f )\n", *v, v[1], v[2], v[3] );
	dllColor4fv( v );
}

static void logColor4i( GLint red, GLint green, GLint blue, GLint alpha )
{
	FS_FPrintf( glw_state.log_fp, "glColor4i\n" );
	dllColor4i( red, green, blue, alpha );
}

static void logColor4iv( const GLint *v )
{
	FS_FPrintf( glw_state.log_fp, "glColor4iv\n" );
	dllColor4iv( v );
}

static void logColor4s( GLshort red, GLshort green, GLshort blue, GLshort alpha )
{
	FS_FPrintf( glw_state.log_fp, "glColor4s\n" );
	dllColor4s( red, green, blue, alpha );
}

static void logColor4sv( const GLshort *v )
{
	FS_FPrintf( glw_state.log_fp, "glColor4sv\n" );
	dllColor4sv( v );
}

// The original log path dispatches this unsigned call to the signed entry.

static void logColor4ub( GLubyte red, GLubyte green, GLubyte blue, GLubyte alpha )
{
	FS_FPrintf( glw_state.log_fp, "glColor4b\n" );
	dllColor4b( red, green, blue, alpha );
}

static void logColor4ubv( const GLubyte *v )
{
	FS_FPrintf( glw_state.log_fp, "glColor4ubv\n" );
	dllColor4ubv( v );
}

static void logColor4ui( GLuint red, GLuint green, GLuint blue, GLuint alpha )
{
	FS_FPrintf( glw_state.log_fp, "glColor4ui\n" );
	dllColor4ui( red, green, blue, alpha );
}

static void logColor4uiv( const GLuint *v )
{
	FS_FPrintf( glw_state.log_fp, "glColor4uiv\n" );
	dllColor4uiv( v );
}

static void logColor4us( GLushort red, GLushort green, GLushort blue, GLushort alpha )
{
	FS_FPrintf( glw_state.log_fp, "glColor4us\n" );
	dllColor4us( red, green, blue, alpha );
}

static void logColor4usv( const GLushort *v )
{
	FS_FPrintf( glw_state.log_fp, "glColor4usv\n" );
	dllColor4usv( v );
}

static void logColorMask( GLboolean red, GLboolean green, GLboolean blue, GLboolean alpha )
{
	FS_FPrintf( glw_state.log_fp, "glColorMask\n" );
	dllColorMask( red, green, blue, alpha );
}

static void logColorMaterial( GLenum face, GLenum mode )
{
	FS_FPrintf( glw_state.log_fp, "glColorMaterial\n" );
	dllColorMaterial( face, mode );
}

static void logColorPointer( GLint size, GLenum type, GLsizei stride, const void *pointer )
{
	FS_FPrintf( glw_state.log_fp, "glColorPointer\n" );
	dllColorPointer( size, type, stride, pointer );
}

static void logCopyPixels( GLint x, GLint y, GLsizei width, GLsizei height, GLenum type )
{
	FS_FPrintf( glw_state.log_fp, "glCopyPixels\n" );
	dllCopyPixels( x, y, width, height, type );
}

static void logCopyTexImage1D( GLenum target, GLint level, GLenum internalFormat, GLint x, GLint y, GLsizei width, GLint border )
{
	FS_FPrintf( glw_state.log_fp, "glCopyTexImage1D\n" );
	dllCopyTexImage1D( target, level, internalFormat, x, y, width, border );
}

static void logCopyTexImage2D( GLenum target, GLint level, GLenum internalFormat, GLint x, GLint y, GLsizei width, GLsizei height, GLint border )
{
	FS_FPrintf( glw_state.log_fp, "glCopyTexImage2D\n" );
	dllCopyTexImage2D( target, level, internalFormat, x, y, width, height, border );
}

static void logCopyTexSubImage1D( GLenum target, GLint level, GLint xoffset, GLint x, GLint y, GLsizei width )
{
	FS_FPrintf( glw_state.log_fp, "glCopyTexSubImage1D\n" );
	dllCopyTexSubImage1D( target, level, xoffset, x, y, width );
}

static void logCopyTexSubImage2D( GLenum target, GLint level, GLint xoffset, GLint yoffset, GLint x, GLint y, GLsizei width, GLsizei height )
{
	FS_FPrintf( glw_state.log_fp, "glCopyTexSubImage2D\n" );
	dllCopyTexSubImage2D( target, level, xoffset, yoffset, x, y, width, height );
}

static void logCullFace( GLenum mode )
{
	FS_FPrintf( glw_state.log_fp, "glCullFace\n" );
	dllCullFace( mode );
}

static void logDeleteLists( GLuint list, GLsizei range )
{
	FS_FPrintf( glw_state.log_fp, "glDeleteLists\n" );
	dllDeleteLists( list, range );
}

static void logDeleteTextures( GLsizei n, const GLuint *textures )
{
	FS_FPrintf( glw_state.log_fp, "glDeleteTextures\n" );
	dllDeleteTextures( n, textures );
}

static void logDepthFunc( GLenum func )
{
	FS_FPrintf( glw_state.log_fp, "glDepthFunc\n" );
	dllDepthFunc( func );
}

static void logDepthMask( GLboolean flag )
{
	FS_FPrintf( glw_state.log_fp, "glDepthMask\n" );
	dllDepthMask( flag );
}

static void logDepthRange( GLclampd zNear, GLclampd zFar )
{
	FS_FPrintf( glw_state.log_fp, "glDepthRange\n" );
	dllDepthRange( zNear, zFar );
}

static void logDisable( GLenum cap )
{
	FS_FPrintf( glw_state.log_fp, "glDisable( 0x%x )\n", cap );
	dllDisable( cap );
}

static void logDisableClientState( GLenum array )
{
	FS_FPrintf( glw_state.log_fp, "glDisableClientState\n" );
	dllDisableClientState( array );
}

static void logDrawArrays( GLenum mode, GLint first, GLsizei count )
{
	FS_FPrintf( glw_state.log_fp, "glDrawArrays\n" );
	dllDrawArrays( mode, first, count );
}

static void logDrawBuffer( GLenum mode )
{
	FS_FPrintf( glw_state.log_fp, "glDrawBuffer\n" );
	dllDrawBuffer( mode );
}

static void logDrawElements( GLenum mode, GLsizei count, GLenum type, const void *indices )
{
	FS_FPrintf( glw_state.log_fp, "glDrawElements\n" );
	dllDrawElements( mode, count, type, indices );
}

static void logDrawPixels( GLsizei width, GLsizei height, GLenum format, GLenum type, const void *pixels )
{
	FS_FPrintf( glw_state.log_fp, "glDrawPixels\n" );
	dllDrawPixels( width, height, format, type, pixels );
}

static void logEdgeFlag( GLboolean flag )
{
	FS_FPrintf( glw_state.log_fp, "glEdgeFlag\n" );
	dllEdgeFlag( flag );
}

static void logEdgeFlagPointer( GLsizei stride, const void *pointer )
{
	FS_FPrintf( glw_state.log_fp, "glEdgeFlagPointer\n" );
	dllEdgeFlagPointer( stride, pointer );
}

static void logEdgeFlagv( const GLboolean *flag )
{
	FS_FPrintf( glw_state.log_fp, "glEdgeFlagv\n" );
	dllEdgeFlagv( flag );
}

static void logEnable( GLenum cap )
{
	FS_FPrintf( glw_state.log_fp, "glEnable( 0x%x )\n", cap );
	dllEnable( cap );
}

static void logEnableClientState( GLenum array )
{
	FS_FPrintf( glw_state.log_fp, "glEnableClientState\n" );
	dllEnableClientState( array );
}

static void logEnd( void )
{
	FS_FPrintf( glw_state.log_fp, "glEnd\n" );
	dllEnd();
}

static void logEndList( void )
{
	FS_FPrintf( glw_state.log_fp, "glEndList\n" );
	dllEndList();
}

static void logEvalCoord1d( GLdouble u )
{
	FS_FPrintf( glw_state.log_fp, "glEvalCoord1d\n" );
	dllEvalCoord1d( u );
}

static void logEvalCoord1dv( const GLdouble *u )
{
	FS_FPrintf( glw_state.log_fp, "glEvalCoord1dv\n" );
	dllEvalCoord1dv( u );
}

static void logEvalCoord1f( GLfloat u )
{
	FS_FPrintf( glw_state.log_fp, "glEvalCoord1f\n" );
	dllEvalCoord1f( u );
}

static void logEvalCoord1fv( const GLfloat *u )
{
	FS_FPrintf( glw_state.log_fp, "glEvalCoord1fv\n" );
	dllEvalCoord1fv( u );
}

static void logEvalCoord2d( GLdouble u, GLdouble v )
{
	FS_FPrintf( glw_state.log_fp, "glEvalCoord2d\n" );
	dllEvalCoord2d( u, v );
}

static void logEvalCoord2dv( const GLdouble *u )
{
	FS_FPrintf( glw_state.log_fp, "glEvalCoord2dv\n" );
	dllEvalCoord2dv( u );
}

static void logEvalCoord2f( GLfloat u, GLfloat v )
{
	FS_FPrintf( glw_state.log_fp, "glEvalCoord2f\n" );
	dllEvalCoord2f( u, v );
}

static void logEvalCoord2fv( const GLfloat *u )
{
	FS_FPrintf( glw_state.log_fp, "glEvalCoord2fv\n" );
	dllEvalCoord2fv( u );
}

static void logEvalMesh1( GLenum mode, GLint i1, GLint i2 )
{
	FS_FPrintf( glw_state.log_fp, "glEvalMesh1\n" );
	dllEvalMesh1( mode, i1, i2 );
}

static void logEvalMesh2( GLenum mode, GLint i1, GLint i2, GLint j1, GLint j2 )
{
	FS_FPrintf( glw_state.log_fp, "glEvalMesh2\n" );
	dllEvalMesh2( mode, i1, i2, j1, j2 );
}

static void logEvalPoint1( GLint i )
{
	FS_FPrintf( glw_state.log_fp, "glEvalPoint1\n" );
	dllEvalPoint1( i );
}

static void logEvalPoint2( GLint i, GLint j )
{
	FS_FPrintf( glw_state.log_fp, "glEvalPoint2\n" );
	dllEvalPoint2( i, j );
}

static void logFeedbackBuffer( GLsizei size, GLenum type, GLfloat *buffer )
{
	FS_FPrintf( glw_state.log_fp, "glFeedbackBuffer\n" );
	dllFeedbackBuffer( size, type, buffer );
}

static void logFinish( void )
{
	FS_FPrintf( glw_state.log_fp, "glFinish\n" );
	dllFinish();
}

static void logFlush( void )
{
	FS_FPrintf( glw_state.log_fp, "glFlush\n" );
	dllFlush();
}

static void logFogf( GLenum pname, GLfloat param )
{
	FS_FPrintf( glw_state.log_fp, "glFogf\n" );
	dllFogf( pname, param );
}

static void logFogfv( GLenum pname, const GLfloat *params )
{
	FS_FPrintf( glw_state.log_fp, "glFogfv\n" );
	dllFogfv( pname, params );
}

static void logFogi( GLenum pname, GLint param )
{
	FS_FPrintf( glw_state.log_fp, "glFogi\n" );
	dllFogi( pname, param );
}

static void logFogiv( GLenum pname, const GLint *params )
{
	FS_FPrintf( glw_state.log_fp, "glFogiv\n" );
	dllFogiv( pname, params );
}

static void logFrontFace( GLenum mode )
{
	FS_FPrintf( glw_state.log_fp, "glFrontFace\n" );
	dllFrontFace( mode );
}

static void logFrustum( GLdouble left, GLdouble right, GLdouble bottom, GLdouble top, GLdouble zNear, GLdouble zFar )
{
	FS_FPrintf( glw_state.log_fp, "glFrustum\n" );
	dllFrustum( left, right, bottom, top, zNear, zFar );
}

static GLuint logGenLists( GLsizei range )
{
	FS_FPrintf( glw_state.log_fp, "glGenLists\n" );
	return dllGenLists( range );
}

static void logGenTextures( GLsizei n, GLuint *textures )
{
	FS_FPrintf( glw_state.log_fp, "glGenTextures\n" );
	dllGenTextures( n, textures );
}

static void logGetBooleanv( GLenum pname, GLboolean *params )
{
	FS_FPrintf( glw_state.log_fp, "glGetBooleanv\n" );
	dllGetBooleanv( pname, params );
}

static void logGetClipPlane( GLenum plane, GLdouble *equation )
{
	FS_FPrintf( glw_state.log_fp, "glGetClipPlane\n" );
	dllGetClipPlane( plane, equation );
}

static void logGetDoublev( GLenum pname, GLdouble *params )
{
	FS_FPrintf( glw_state.log_fp, "glGetDoublev\n" );
	dllGetDoublev( pname, params );
}

static GLenum logGetError( void )
{
	FS_FPrintf( glw_state.log_fp, "glGetError\n" );
	return dllGetError();
}

static void logGetFloatv( GLenum pname, GLfloat *params )
{
	FS_FPrintf( glw_state.log_fp, "glGetFloatv\n" );
	dllGetFloatv( pname, params );
}

static void logGetIntegerv( GLenum pname, GLint *params )
{
	FS_FPrintf( glw_state.log_fp, "glGetIntegerv\n" );
	dllGetIntegerv( pname, params );
}

static void logGetLightfv( GLenum light, GLenum pname, GLfloat *params )
{
	FS_FPrintf( glw_state.log_fp, "glGetLightfv\n" );
	dllGetLightfv( light, pname, params );
}

static void logGetLightiv( GLenum light, GLenum pname, GLint *params )
{
	FS_FPrintf( glw_state.log_fp, "glGetLightiv\n" );
	dllGetLightiv( light, pname, params );
}

static void logGetMapdv( GLenum target, GLenum query, GLdouble *v )
{
	FS_FPrintf( glw_state.log_fp, "glGetMapdv\n" );
	dllGetMapdv( target, query, v );
}

static void logGetMapfv( GLenum target, GLenum query, GLfloat *v )
{
	FS_FPrintf( glw_state.log_fp, "glGetMapfv\n" );
	dllGetMapfv( target, query, v );
}

static void logGetMapiv( GLenum target, GLenum query, GLint *v )
{
	FS_FPrintf( glw_state.log_fp, "glGetMapiv\n" );
	dllGetMapiv( target, query, v );
}

static void logGetMaterialfv( GLenum face, GLenum pname, GLfloat *params )
{
	FS_FPrintf( glw_state.log_fp, "glGetMaterialfv\n" );
	dllGetMaterialfv( face, pname, params );
}

static void logGetMaterialiv( GLenum face, GLenum pname, GLint *params )
{
	FS_FPrintf( glw_state.log_fp, "glGetMaterialiv\n" );
	dllGetMaterialiv( face, pname, params );
}

static void logGetPixelMapfv( GLenum map, GLfloat *values )
{
	FS_FPrintf( glw_state.log_fp, "glGetPixelMapfv\n" );
	dllGetPixelMapfv( map, values );
}

static void logGetPixelMapuiv( GLenum map, GLuint *values )
{
	FS_FPrintf( glw_state.log_fp, "glGetPixelMapuiv\n" );
	dllGetPixelMapuiv( map, values );
}

static void logGetPixelMapusv( GLenum map, GLushort *values )
{
	FS_FPrintf( glw_state.log_fp, "glGetPixelMapusv\n" );
	dllGetPixelMapusv( map, values );
}

static void logGetPointerv( GLenum pname, GLvoid **params )
{
	FS_FPrintf( glw_state.log_fp, "glGetPointerv\n" );
	dllGetPointerv( pname, params );
}

static void logGetPolygonStipple( GLubyte *mask )
{
	FS_FPrintf( glw_state.log_fp, "glGetPolygonStipple\n" );
	dllGetPolygonStipple( mask );
}

static const GLubyte *logGetString( GLenum name )
{
	FS_FPrintf( glw_state.log_fp, "glGetString\n" );
	return dllGetString( name );
}

static void logGetTexEnvfv( GLenum target, GLenum pname, GLfloat *params )
{
	FS_FPrintf( glw_state.log_fp, "glGetTexEnvfv\n" );
	dllGetTexEnvfv( target, pname, params );
}

static void logGetTexEnviv( GLenum target, GLenum pname, GLint *params )
{
	FS_FPrintf( glw_state.log_fp, "glGetTexEnviv\n" );
	dllGetTexEnviv( target, pname, params );
}

static void logGetTexGendv( GLenum coord, GLenum pname, GLdouble *params )
{
	FS_FPrintf( glw_state.log_fp, "glGetTexGendv\n" );
	dllGetTexGendv( coord, pname, params );
}

static void logGetTexGenfv( GLenum coord, GLenum pname, GLfloat *params )
{
	FS_FPrintf( glw_state.log_fp, "glGetTexGenfv\n" );
	dllGetTexGenfv( coord, pname, params );
}

static void logGetTexGeniv( GLenum coord, GLenum pname, GLint *params )
{
	FS_FPrintf( glw_state.log_fp, "glGetTexGeniv\n" );
	dllGetTexGeniv( coord, pname, params );
}

static void logGetTexImage( GLenum target, GLint level, GLenum format, GLenum type, void *pixels )
{
	FS_FPrintf( glw_state.log_fp, "glGetTexImage\n" );
	dllGetTexImage( target, level, format, type, pixels );
}

static void logGetTexLevelParameterfv( GLenum target, GLint level, GLenum pname, GLfloat *params )
{
	FS_FPrintf( glw_state.log_fp, "glGetTexLevelParameterfv\n" );
	dllGetTexLevelParameterfv( target, level, pname, params );
}

static void logGetTexLevelParameteriv( GLenum target, GLint level, GLenum pname, GLint *params )
{
	FS_FPrintf( glw_state.log_fp, "glGetTexLevelParameteriv\n" );
	dllGetTexLevelParameteriv( target, level, pname, params );
}

static void logGetTexParameterfv( GLenum target, GLenum pname, GLfloat *params )
{
	FS_FPrintf( glw_state.log_fp, "glGetTexParameterfv\n" );
	dllGetTexParameterfv( target, pname, params );
}

static void logGetTexParameteriv( GLenum target, GLenum pname, GLint *params )
{
	FS_FPrintf( glw_state.log_fp, "glGetTexParameteriv\n" );
	dllGetTexParameteriv( target, pname, params );
}

static void logHint( GLenum target, GLenum mode )
{
	FS_FPrintf( glw_state.log_fp, "glHint( 0x%x, 0x%x )\n", target, mode );
	dllHint( target, mode );
}

static void logIndexMask( GLuint mask )
{
	FS_FPrintf( glw_state.log_fp, "glIndexMask\n" );
	dllIndexMask( mask );
}

static void logIndexPointer( GLenum type, GLsizei stride, const void *pointer )
{
	FS_FPrintf( glw_state.log_fp, "glIndexPointer\n" );
	dllIndexPointer( type, stride, pointer );
}

static void logIndexd( GLdouble c )
{
	FS_FPrintf( glw_state.log_fp, "glIndexd\n" );
	dllIndexd( c );
}

static void logIndexdv( const GLdouble *c )
{
	FS_FPrintf( glw_state.log_fp, "glIndexdv\n" );
	dllIndexdv( c );
}

static void logIndexf( GLfloat c )
{
	FS_FPrintf( glw_state.log_fp, "glIndexf\n" );
	dllIndexf( c );
}

static void logIndexfv( const GLfloat *c )
{
	FS_FPrintf( glw_state.log_fp, "glIndexfv\n" );
	dllIndexfv( c );
}

static void logIndexi( GLint c )
{
	FS_FPrintf( glw_state.log_fp, "glIndexi\n" );
	dllIndexi( c );
}

static void logIndexiv( const GLint *c )
{
	FS_FPrintf( glw_state.log_fp, "glIndexiv\n" );
	dllIndexiv( c );
}

static void logIndexs( GLshort c )
{
	FS_FPrintf( glw_state.log_fp, "glIndexs\n" );
	dllIndexs( c );
}

static void logIndexsv( const GLshort *c )
{
	FS_FPrintf( glw_state.log_fp, "glIndexsv\n" );
	dllIndexsv( c );
}

static void logIndexub( GLubyte c )
{
	FS_FPrintf( glw_state.log_fp, "glIndexub\n" );
	dllIndexub( c );
}

static void logIndexubv( const GLubyte *c )
{
	FS_FPrintf( glw_state.log_fp, "glIndexubv\n" );
	dllIndexubv( c );
}

static void logInitNames( void )
{
	FS_FPrintf( glw_state.log_fp, "glInitNames\n" );
	dllInitNames();
}

static void logInterleavedArrays( GLenum format, GLsizei stride, const void *pointer )
{
	FS_FPrintf( glw_state.log_fp, "glInterleavedArrays\n" );
	dllInterleavedArrays( format, stride, pointer );
}

static GLboolean logIsEnabled( GLenum cap )
{
	FS_FPrintf( glw_state.log_fp, "glIsEnabled\n" );
	return dllIsEnabled( cap );
}

static GLboolean logIsList( GLuint list )
{
	FS_FPrintf( glw_state.log_fp, "glIsList\n" );
	return dllIsList( list );
}

static GLboolean logIsTexture( GLuint texture )
{
	FS_FPrintf( glw_state.log_fp, "glIsTexture\n" );
	return dllIsTexture( texture );
}

static void logLightModelf( GLenum pname, GLfloat param )
{
	FS_FPrintf( glw_state.log_fp, "glLightModelf\n" );
	dllLightModelf( pname, param );
}

static void logLightModelfv( GLenum pname, const GLfloat *params )
{
	FS_FPrintf( glw_state.log_fp, "glLightModelfv\n" );
	dllLightModelfv( pname, params );
}

static void logLightModeli( GLenum pname, GLint param )
{
	FS_FPrintf( glw_state.log_fp, "glLightModeli\n" );
	dllLightModeli( pname, param );
}

static void logLightModeliv( GLenum pname, const GLint *params )
{
	FS_FPrintf( glw_state.log_fp, "glLightModeliv\n" );
	dllLightModeliv( pname, params );
}

static void logLightf( GLenum light, GLenum pname, GLfloat param )
{
	FS_FPrintf( glw_state.log_fp, "glLightf\n" );
	dllLightf( light, pname, param );
}

static void logLightfv( GLenum light, GLenum pname, const GLfloat *params )
{
	FS_FPrintf( glw_state.log_fp, "glLightfv\n" );
	dllLightfv( light, pname, params );
}

static void logLighti( GLenum light, GLenum pname, GLint param )
{
	FS_FPrintf( glw_state.log_fp, "glLighti\n" );
	dllLighti( light, pname, param );
}

static void logLightiv( GLenum light, GLenum pname, const GLint *params )
{
	FS_FPrintf( glw_state.log_fp, "glLightiv\n" );
	dllLightiv( light, pname, params );
}

static void logLineStipple( GLint factor, GLushort pattern )
{
	FS_FPrintf( glw_state.log_fp, "glLineStipple\n" );
	dllLineStipple( factor, pattern );
}

static void logLineWidth( GLfloat width )
{
	FS_FPrintf( glw_state.log_fp, "glLineWidth\n" );
	dllLineWidth( width );
}

static void logListBase( GLuint base )
{
	FS_FPrintf( glw_state.log_fp, "glListBase\n" );
	dllListBase( base );
}

static void logLoadIdentity( void )
{
	FS_FPrintf( glw_state.log_fp, "glLoadIdentity\n" );
	dllLoadIdentity();
}

static void logLoadMatrixd( const GLdouble *m )
{
	FS_FPrintf( glw_state.log_fp, "glLoadMatrixd\n" );
	dllLoadMatrixd( m );
}

static void logLoadMatrixf( const GLfloat *m )
{
	FS_FPrintf( glw_state.log_fp, "glLoadMatrixf\n" );
	dllLoadMatrixf( m );
}

static void logLoadName( GLuint name )
{
	FS_FPrintf( glw_state.log_fp, "glLoadName\n" );
	dllLoadName( name );
}

static void logLogicOp( GLenum opcode )
{
	FS_FPrintf( glw_state.log_fp, "glLogicOp\n" );
	dllLogicOp( opcode );
}

static void logMap1d( GLenum target, GLdouble u1, GLdouble u2, GLint stride, GLint order, const GLdouble *points )
{
	FS_FPrintf( glw_state.log_fp, "glMap1d\n" );
	dllMap1d( target, u1, u2, stride, order, points );
}

static void logMap1f( GLenum target, GLfloat u1, GLfloat u2, GLint stride, GLint order, const GLfloat *points )
{
	FS_FPrintf( glw_state.log_fp, "glMap1f\n" );
	dllMap1f( target, u1, u2, stride, order, points );
}

static void logMap2d( GLenum target, GLdouble u1, GLdouble u2, GLint ustride, GLint uorder, GLdouble v1, GLdouble v2, GLint vstride, GLint vorder, const GLdouble *points )
{
	FS_FPrintf( glw_state.log_fp, "glMap2d\n" );
	dllMap2d( target, u1, u2, ustride, uorder, v1, v2, vstride, vorder, points );
}

static void logMap2f( GLenum target, GLfloat u1, GLfloat u2, GLint ustride, GLint uorder, GLfloat v1, GLfloat v2, GLint vstride, GLint vorder, const GLfloat *points )
{
	FS_FPrintf( glw_state.log_fp, "glMap2f\n" );
	dllMap2f( target, u1, u2, ustride, uorder, v1, v2, vstride, vorder, points );
}

static void logMapGrid1d( GLint un, GLdouble u1, GLdouble u2 )
{
	FS_FPrintf( glw_state.log_fp, "glMapGrid1d\n" );
	dllMapGrid1d( un, u1, u2 );
}

static void logMapGrid1f( GLint un, GLfloat u1, GLfloat u2 )
{
	FS_FPrintf( glw_state.log_fp, "glMapGrid1f\n" );
	dllMapGrid1f( un, u1, u2 );
}

static void logMapGrid2d( GLint un, GLdouble u1, GLdouble u2, GLint vn, GLdouble v1, GLdouble v2 )
{
	FS_FPrintf( glw_state.log_fp, "glMapGrid2d\n" );
	dllMapGrid2d( un, u1, u2, vn, v1, v2 );
}

static void logMapGrid2f( GLint un, GLfloat u1, GLfloat u2, GLint vn, GLfloat v1, GLfloat v2 )
{
	FS_FPrintf( glw_state.log_fp, "glMapGrid2f\n" );
	dllMapGrid2f( un, u1, u2, vn, v1, v2 );
}

static void logMaterialf( GLenum face, GLenum pname, GLfloat param )
{
	FS_FPrintf( glw_state.log_fp, "glMaterialf\n" );
	dllMaterialf( face, pname, param );
}

static void logMaterialfv( GLenum face, GLenum pname, const GLfloat *params )
{
	FS_FPrintf( glw_state.log_fp, "glMaterialfv\n" );
	dllMaterialfv( face, pname, params );
}

static void logMateriali( GLenum face, GLenum pname, GLint param )
{
	FS_FPrintf( glw_state.log_fp, "glMateriali\n" );
	dllMateriali( face, pname, param );
}

static void logMaterialiv( GLenum face, GLenum pname, const GLint *params )
{
	FS_FPrintf( glw_state.log_fp, "glMaterialiv\n" );
	dllMaterialiv( face, pname, params );
}

static void logMatrixMode( GLenum mode )
{
	FS_FPrintf( glw_state.log_fp, "glMatrixMode\n" );
	dllMatrixMode( mode );
}

static void logMultMatrixd( const GLdouble *m )
{
	FS_FPrintf( glw_state.log_fp, "glMultMatrixd\n" );
	dllMultMatrixd( m );
}

static void logMultMatrixf( const GLfloat *m )
{
	FS_FPrintf( glw_state.log_fp, "glMultMatrixf\n" );
	dllMultMatrixf( m );
}

static void logNewList( GLuint list, GLenum mode )
{
	FS_FPrintf( glw_state.log_fp, "glNewList\n" );
	dllNewList( list, mode );
}

static void logNormal3b( GLbyte nx, GLbyte ny, GLbyte nz )
{
	FS_FPrintf( glw_state.log_fp, "glNormal3b\n" );
	dllNormal3b( nx, ny, nz );
}

static void logNormal3bv( const GLbyte *v )
{
	FS_FPrintf( glw_state.log_fp, "glNormal3bv\n" );
	dllNormal3bv( v );
}

static void logNormal3d( GLdouble nx, GLdouble ny, GLdouble nz )
{
	FS_FPrintf( glw_state.log_fp, "glNormal3d\n" );
	dllNormal3d( nx, ny, nz );
}

static void logNormal3dv( const GLdouble *v )
{
	FS_FPrintf( glw_state.log_fp, "glNormal3dv\n" );
	dllNormal3dv( v );
}

static void logNormal3f( GLfloat nx, GLfloat ny, GLfloat nz )
{
	FS_FPrintf( glw_state.log_fp, "glNormal3f\n" );
	dllNormal3f( nx, ny, nz );
}

static void logNormal3fv( const GLfloat *v )
{
	FS_FPrintf( glw_state.log_fp, "glNormal3fv\n" );
	dllNormal3fv( v );
}

static void logNormal3i( GLint nx, GLint ny, GLint nz )
{
	FS_FPrintf( glw_state.log_fp, "glNormal3i\n" );
	dllNormal3i( nx, ny, nz );
}

static void logNormal3iv( const GLint *v )
{
	FS_FPrintf( glw_state.log_fp, "glNormal3iv\n" );
	dllNormal3iv( v );
}

static void logNormal3s( GLshort nx, GLshort ny, GLshort nz )
{
	FS_FPrintf( glw_state.log_fp, "glNormal3s\n" );
	dllNormal3s( nx, ny, nz );
}

static void logNormal3sv( const GLshort *v )
{
	FS_FPrintf( glw_state.log_fp, "glNormal3sv\n" );
	dllNormal3sv( v );
}

static void logNormalPointer( GLenum type, GLsizei stride, const void *pointer )
{
	FS_FPrintf( glw_state.log_fp, "glNormalPointer\n" );
	dllNormalPointer( type, stride, pointer );
}

static void logOrtho( GLdouble left, GLdouble right, GLdouble bottom, GLdouble top, GLdouble zNear, GLdouble zFar )
{
	FS_FPrintf( glw_state.log_fp, "glOrtho\n" );
	dllOrtho( left, right, bottom, top, zNear, zFar );
}

static void logPassThrough( GLfloat token )
{
	FS_FPrintf( glw_state.log_fp, "glPassThrough\n" );
	dllPassThrough( token );
}

static void logPixelMapfv( GLenum map, GLsizei mapsize, const GLfloat *values )
{
	FS_FPrintf( glw_state.log_fp, "glPixelMapfv\n" );
	dllPixelMapfv( map, mapsize, values );
}

static void logPixelMapuiv( GLenum map, GLsizei mapsize, const GLuint *values )
{
	FS_FPrintf( glw_state.log_fp, "glPixelMapuiv\n" );
	dllPixelMapuiv( map, mapsize, values );
}

static void logPixelMapusv( GLenum map, GLsizei mapsize, const GLushort *values )
{
	FS_FPrintf( glw_state.log_fp, "glPixelMapusv\n" );
	dllPixelMapusv( map, mapsize, values );
}

static void logPixelStoref( GLenum pname, GLfloat param )
{
	FS_FPrintf( glw_state.log_fp, "glPixelStoref\n" );
	dllPixelStoref( pname, param );
}

static void logPixelStorei( GLenum pname, GLint param )
{
	FS_FPrintf( glw_state.log_fp, "glPixelStorei\n" );
	dllPixelStorei( pname, param );
}

static void logPixelTransferf( GLenum pname, GLfloat param )
{
	FS_FPrintf( glw_state.log_fp, "glPixelTransferf\n" );
	dllPixelTransferf( pname, param );
}

static void logPixelTransferi( GLenum pname, GLint param )
{
	FS_FPrintf( glw_state.log_fp, "glPixelTransferi\n" );
	dllPixelTransferi( pname, param );
}

static void logPixelZoom( GLfloat xfactor, GLfloat yfactor )
{
	FS_FPrintf( glw_state.log_fp, "glPixelZoom\n" );
	dllPixelZoom( xfactor, yfactor );
}

static void logPointSize( GLfloat size )
{
	FS_FPrintf( glw_state.log_fp, "glPointSize\n" );
	dllPointSize( size );
}

static void logPolygonMode( GLenum face, GLenum mode )
{
	FS_FPrintf( glw_state.log_fp, "glPolygonMode( 0x%x, 0x%x )\n", face, mode );
	dllPolygonMode( face, mode );
}

static void logPolygonOffset( GLfloat factor, GLfloat units )
{
	FS_FPrintf( glw_state.log_fp, "glPolygonOffset\n" );
	dllPolygonOffset( factor, units );
}

static void logPolygonStipple( const GLubyte *mask )
{
	FS_FPrintf( glw_state.log_fp, "glPolygonStipple\n" );
	dllPolygonStipple( mask );
}

static void logPopAttrib( void )
{
	FS_FPrintf( glw_state.log_fp, "glPopAttrib\n" );
	dllPopAttrib();
}

static void logPopClientAttrib( void )
{
	FS_FPrintf( glw_state.log_fp, "glPopClientAttrib\n" );
	dllPopClientAttrib();
}

static void logPopMatrix( void )
{
	FS_FPrintf( glw_state.log_fp, "glPopMatrix\n" );
	dllPopMatrix();
}

static void logPopName( void )
{
	FS_FPrintf( glw_state.log_fp, "glPopName\n" );
	dllPopName();
}

static void logPrioritizeTextures( GLsizei n, const GLuint *textures, const GLclampf *priorities )
{
	FS_FPrintf( glw_state.log_fp, "glPrioritizeTextures\n" );
	dllPrioritizeTextures( n, textures, priorities );
}

static void logPushAttrib( GLbitfield mask )
{
	FS_FPrintf( glw_state.log_fp, "glPushAttrib\n" );
	dllPushAttrib( mask );
}

static void logPushClientAttrib( GLbitfield mask )
{
	FS_FPrintf( glw_state.log_fp, "glPushClientAttrib\n" );
	dllPushClientAttrib( mask );
}

static void logPushMatrix( void )
{
	FS_FPrintf( glw_state.log_fp, "glPushMatrix\n" );
	dllPushMatrix();
}

static void logPushName( GLuint name )
{
	FS_FPrintf( glw_state.log_fp, "glPushName\n" );
	dllPushName( name );
}

static void logRasterPos2d( GLdouble x, GLdouble y )
{
	FS_FPrintf( glw_state.log_fp, "glRasterPot2d\n" );
	dllRasterPos2d( x, y );
}

static void logRasterPos2dv( const GLdouble *v )
{
	FS_FPrintf( glw_state.log_fp, "glRasterPos2dv\n" );
	dllRasterPos2dv( v );
}

static void logRasterPos2f( GLfloat x, GLfloat y )
{
	FS_FPrintf( glw_state.log_fp, "glRasterPos2f\n" );
	dllRasterPos2f( x, y );
}

static void logRasterPos2fv( const GLfloat *v )
{
	FS_FPrintf( glw_state.log_fp, "glRasterPos2dv\n" );
	dllRasterPos2fv( v );
}

static void logRasterPos2i( GLint x, GLint y )
{
	FS_FPrintf( glw_state.log_fp, "glRasterPos2if\n" );
	dllRasterPos2i( x, y );
}

static void logRasterPos2iv( const GLint *v )
{
	FS_FPrintf( glw_state.log_fp, "glRasterPos2iv\n" );
	dllRasterPos2iv( v );
}

static void logRasterPos2s( GLshort x, GLshort y )
{
	FS_FPrintf( glw_state.log_fp, "glRasterPos2s\n" );
	dllRasterPos2s( x, y );
}

static void logRasterPos2sv( const GLshort *v )
{
	FS_FPrintf( glw_state.log_fp, "glRasterPos2sv\n" );
	dllRasterPos2sv( v );
}

static void logRasterPos3d( GLdouble x, GLdouble y, GLdouble z )
{
	FS_FPrintf( glw_state.log_fp, "glRasterPos3d\n" );
	dllRasterPos3d( x, y, z );
}

static void logRasterPos3dv( const GLdouble *v )
{
	FS_FPrintf( glw_state.log_fp, "glRasterPos3dv\n" );
	dllRasterPos3dv( v );
}

static void logRasterPos3f( GLfloat x, GLfloat y, GLfloat z )
{
	FS_FPrintf( glw_state.log_fp, "glRasterPos3f\n" );
	dllRasterPos3f( x, y, z );
}

static void logRasterPos3fv( const GLfloat *v )
{
	FS_FPrintf( glw_state.log_fp, "glRasterPos3fv\n" );
	dllRasterPos3fv( v );
}

static void logRasterPos3i( GLint x, GLint y, GLint z )
{
	FS_FPrintf( glw_state.log_fp, "glRasterPos3i\n" );
	dllRasterPos3i( x, y, z );
}

static void logRasterPos3iv( const GLint *v )
{
	FS_FPrintf( glw_state.log_fp, "glRasterPos3iv\n" );
	dllRasterPos3iv( v );
}

static void logRasterPos3s( GLshort x, GLshort y, GLshort z )
{
	FS_FPrintf( glw_state.log_fp, "glRasterPos3s\n" );
	dllRasterPos3s( x, y, z );
}

static void logRasterPos3sv( const GLshort *v )
{
	FS_FPrintf( glw_state.log_fp, "glRasterPos3sv\n" );
	dllRasterPos3sv( v );
}

static void logRasterPos4d( GLdouble x, GLdouble y, GLdouble z, GLdouble w )
{
	FS_FPrintf( glw_state.log_fp, "glRasterPos4d\n" );
	dllRasterPos4d( x, y, z, w );
}

static void logRasterPos4dv( const GLdouble *v )
{
	FS_FPrintf( glw_state.log_fp, "glRasterPos4dv\n" );
	dllRasterPos4dv( v );
}

static void logRasterPos4f( GLfloat x, GLfloat y, GLfloat z, GLfloat w )
{
	FS_FPrintf( glw_state.log_fp, "glRasterPos4f\n" );
	dllRasterPos4f( x, y, z, w );
}

static void logRasterPos4fv( const GLfloat *v )
{
	FS_FPrintf( glw_state.log_fp, "glRasterPos4fv\n" );
	dllRasterPos4fv( v );
}

static void logRasterPos4i( GLint x, GLint y, GLint z, GLint w )
{
	FS_FPrintf( glw_state.log_fp, "glRasterPos4i\n" );
	dllRasterPos4i( x, y, z, w );
}

static void logRasterPos4iv( const GLint *v )
{
	FS_FPrintf( glw_state.log_fp, "glRasterPos4iv\n" );
	dllRasterPos4iv( v );
}

static void logRasterPos4s( GLshort x, GLshort y, GLshort z, GLshort w )
{
	FS_FPrintf( glw_state.log_fp, "glRasterPos4s\n" );
	dllRasterPos4s( x, y, z, w );
}

static void logRasterPos4sv( const GLshort *v )
{
	FS_FPrintf( glw_state.log_fp, "glRasterPos4sv\n" );
	dllRasterPos4sv( v );
}

static void logReadBuffer( GLenum mode )
{
	FS_FPrintf( glw_state.log_fp, "glReadBuffer\n" );
	dllReadBuffer( mode );
}

static void logReadPixels( GLint x, GLint y, GLsizei width, GLsizei height, GLenum format, GLenum type, void *pixels )
{
	FS_FPrintf( glw_state.log_fp, "glReadPixels\n" );
	dllReadPixels( x, y, width, height, format, type, pixels );
}

static void logRectd( GLdouble x1, GLdouble y1, GLdouble x2, GLdouble y2 )
{
	FS_FPrintf( glw_state.log_fp, "glRectd\n" );
	dllRectd( x1, y1, x2, y2 );
}

static void logRectdv( const GLdouble *v1, const GLdouble *v2 )
{
	FS_FPrintf( glw_state.log_fp, "glRectdv\n" );
	dllRectdv( v1, v2 );
}

static void logRectf( GLfloat x1, GLfloat y1, GLfloat x2, GLfloat y2 )
{
	FS_FPrintf( glw_state.log_fp, "glRectf\n" );
	dllRectf( x1, y1, x2, y2 );
}

static void logRectfv( const GLfloat *v1, const GLfloat *v2 )
{
	FS_FPrintf( glw_state.log_fp, "glRectfv\n" );
	dllRectfv( v1, v2 );
}

static void logRecti( GLint x1, GLint y1, GLint x2, GLint y2 )
{
	FS_FPrintf( glw_state.log_fp, "glRecti\n" );
	dllRecti( x1, y1, x2, y2 );
}

static void logRectiv( const GLint *v1, const GLint *v2 )
{
	FS_FPrintf( glw_state.log_fp, "glRectiv\n" );
	dllRectiv( v1, v2 );
}

static void logRects( GLshort x1, GLshort y1, GLshort x2, GLshort y2 )
{
	FS_FPrintf( glw_state.log_fp, "glRects\n" );
	dllRects( x1, y1, x2, y2 );
}

static void logRectsv( const GLshort *v1, const GLshort *v2 )
{
	FS_FPrintf( glw_state.log_fp, "glRectsv\n" );
	dllRectsv( v1, v2 );
}

static GLint logRenderMode( GLenum mode )
{
	FS_FPrintf( glw_state.log_fp, "glRenderMode\n" );
	return dllRenderMode( mode );
}

static void logRotated( GLdouble angle, GLdouble x, GLdouble y, GLdouble z )
{
	FS_FPrintf( glw_state.log_fp, "glRotated\n" );
	dllRotated( angle, x, y, z );
}

static void logRotatef( GLfloat angle, GLfloat x, GLfloat y, GLfloat z )
{
	FS_FPrintf( glw_state.log_fp, "glRotatef\n" );
	dllRotatef( angle, x, y, z );
}

static void logScaled( GLdouble x, GLdouble y, GLdouble z )
{
	FS_FPrintf( glw_state.log_fp, "glScaled\n" );
	dllScaled( x, y, z );
}

static void logScalef( GLfloat x, GLfloat y, GLfloat z )
{
	FS_FPrintf( glw_state.log_fp, "glScalef\n" );
	dllScalef( x, y, z );
}

static void logScissor( GLint x, GLint y, GLsizei width, GLsizei height )
{
	FS_FPrintf( glw_state.log_fp, "glScissor\n" );
	dllScissor( x, y, width, height );
}

static void logSelectBuffer( GLsizei size, GLuint *buffer )
{
	FS_FPrintf( glw_state.log_fp, "glSelectBuffer\n" );
	dllSelectBuffer( size, buffer );
}

static void logShadeModel( GLenum mode )
{
	FS_FPrintf( glw_state.log_fp, "glShadeModel\n" );
	dllShadeModel( mode );
}

static void logStencilFunc( GLenum func, GLint ref, GLuint mask )
{
	FS_FPrintf( glw_state.log_fp, "glStencilFunc\n" );
	dllStencilFunc( func, ref, mask );
}

static void logStencilMask( GLuint mask )
{
	FS_FPrintf( glw_state.log_fp, "glStencilMask\n" );
	dllStencilMask( mask );
}

static void logStencilOp( GLenum fail, GLenum zfail, GLenum zpass )
{
	FS_FPrintf( glw_state.log_fp, "glStencilOp\n" );
	dllStencilOp( fail, zfail, zpass );
}

static void logTexCoord1d( GLdouble s )
{
	FS_FPrintf( glw_state.log_fp, "glTexCoord1d\n" );
	dllTexCoord1d( s );
}

static void logTexCoord1dv( const GLdouble *v )
{
	FS_FPrintf( glw_state.log_fp, "glTexCoord1dv\n" );
	dllTexCoord1dv( v );
}

static void logTexCoord1f( GLfloat s )
{
	FS_FPrintf( glw_state.log_fp, "glTexCoord1f\n" );
	dllTexCoord1f( s );
}

static void logTexCoord1fv( const GLfloat *v )
{
	FS_FPrintf( glw_state.log_fp, "glTexCoord1fv\n" );
	dllTexCoord1fv( v );
}

static void logTexCoord1i( GLint s )
{
	FS_FPrintf( glw_state.log_fp, "glTexCoord1i\n" );
	dllTexCoord1i( s );
}

static void logTexCoord1iv( const GLint *v )
{
	FS_FPrintf( glw_state.log_fp, "glTexCoord1iv\n" );
	dllTexCoord1iv( v );
}

static void logTexCoord1s( GLshort s )
{
	FS_FPrintf( glw_state.log_fp, "glTexCoord1s\n" );
	dllTexCoord1s( s );
}

static void logTexCoord1sv( const GLshort *v )
{
	FS_FPrintf( glw_state.log_fp, "glTexCoord1sv\n" );
	dllTexCoord1sv( v );
}

static void logTexCoord2d( GLdouble s, GLdouble t )
{
	FS_FPrintf( glw_state.log_fp, "glTexCoord2d\n" );
	dllTexCoord2d( s, t );
}

static void logTexCoord2dv( const GLdouble *v )
{
	FS_FPrintf( glw_state.log_fp, "glTexCoord2dv\n" );
	dllTexCoord2dv( v );
}

static void logTexCoord2f( GLfloat s, GLfloat t )
{
	FS_FPrintf( glw_state.log_fp, "glTexCoord2f\n" );
	dllTexCoord2f( s, t );
}

static void logTexCoord2fv( const GLfloat *v )
{
	FS_FPrintf( glw_state.log_fp, "glTexCoord2fv\n" );
	dllTexCoord2fv( v );
}

static void logTexCoord2i( GLint s, GLint t )
{
	FS_FPrintf( glw_state.log_fp, "glTexCoord2i\n" );
	dllTexCoord2i( s, t );
}

static void logTexCoord2iv( const GLint *v )
{
	FS_FPrintf( glw_state.log_fp, "glTexCoord2iv\n" );
	dllTexCoord2iv( v );
}

static void logTexCoord2s( GLshort s, GLshort t )
{
	FS_FPrintf( glw_state.log_fp, "glTexCoord2s\n" );
	dllTexCoord2s( s, t );
}

static void logTexCoord2sv( const GLshort *v )
{
	FS_FPrintf( glw_state.log_fp, "glTexCoord2sv\n" );
	dllTexCoord2sv( v );
}

static void logTexCoord3d( GLdouble s, GLdouble t, GLdouble r )
{
	FS_FPrintf( glw_state.log_fp, "glTexCoord3d\n" );
	dllTexCoord3d( s, t, r );
}

static void logTexCoord3dv( const GLdouble *v )
{
	FS_FPrintf( glw_state.log_fp, "glTexCoord3dv\n" );
	dllTexCoord3dv( v );
}

static void logTexCoord3f( GLfloat s, GLfloat t, GLfloat r )
{
	FS_FPrintf( glw_state.log_fp, "glTexCoord3f\n" );
	dllTexCoord3f( s, t, r );
}

static void logTexCoord3fv( const GLfloat *v )
{
	FS_FPrintf( glw_state.log_fp, "glTexCoord3fv\n" );
	dllTexCoord3fv( v );
}

static void logTexCoord3i( GLint s, GLint t, GLint r )
{
	FS_FPrintf( glw_state.log_fp, "glTexCoord3i\n" );
	dllTexCoord3i( s, t, r );
}

static void logTexCoord3iv( const GLint *v )
{
	FS_FPrintf( glw_state.log_fp, "glTexCoord3iv\n" );
	dllTexCoord3iv( v );
}

static void logTexCoord3s( GLshort s, GLshort t, GLshort r )
{
	FS_FPrintf( glw_state.log_fp, "glTexCoord3s\n" );
	dllTexCoord3s( s, t, r );
}

static void logTexCoord3sv( const GLshort *v )
{
	FS_FPrintf( glw_state.log_fp, "glTexCoord3sv\n" );
	dllTexCoord3sv( v );
}

static void logTexCoord4d( GLdouble s, GLdouble t, GLdouble r, GLdouble q )
{
	FS_FPrintf( glw_state.log_fp, "glTexCoord4d\n" );
	dllTexCoord4d( s, t, r, q );
}

static void logTexCoord4dv( const GLdouble *v )
{
	FS_FPrintf( glw_state.log_fp, "glTexCoord4dv\n" );
	dllTexCoord4dv( v );
}

static void logTexCoord4f( GLfloat s, GLfloat t, GLfloat r, GLfloat q )
{
	FS_FPrintf( glw_state.log_fp, "glTexCoord4f\n" );
	dllTexCoord4f( s, t, r, q );
}

static void logTexCoord4fv( const GLfloat *v )
{
	FS_FPrintf( glw_state.log_fp, "glTexCoord4fv\n" );
	dllTexCoord4fv( v );
}

static void logTexCoord4i( GLint s, GLint t, GLint r, GLint q )
{
	FS_FPrintf( glw_state.log_fp, "glTexCoord4i\n" );
	dllTexCoord4i( s, t, r, q );
}

static void logTexCoord4iv( const GLint *v )
{
	FS_FPrintf( glw_state.log_fp, "glTexCoord4iv\n" );
	dllTexCoord4iv( v );
}

static void logTexCoord4s( GLshort s, GLshort t, GLshort r, GLshort q )
{
	FS_FPrintf( glw_state.log_fp, "glTexCoord4s\n" );
	dllTexCoord4s( s, t, r, q );
}

static void logTexCoord4sv( const GLshort *v )
{
	FS_FPrintf( glw_state.log_fp, "glTexCoord4sv\n" );
	dllTexCoord4sv( v );
}

static void logTexCoordPointer( GLint size, GLenum type, GLsizei stride, const void *pointer )
{
	FS_FPrintf( glw_state.log_fp, "glTexCoordPointer\n" );
	dllTexCoordPointer( size, type, stride, pointer );
}

static void logTexEnvf( GLenum target, GLenum pname, GLfloat param )
{
	FS_FPrintf( glw_state.log_fp, "glTexEnvf( 0x%x, 0x%x, %f )\n", target, pname, param );
	dllTexEnvf( target, pname, param );
}

static void logTexEnvfv( GLenum target, GLenum pname, const GLfloat *params )
{
	FS_FPrintf( glw_state.log_fp, "glTexEnvfv\n" );
	dllTexEnvfv( target, pname, params );
}

static void logTexEnvi( GLenum target, GLenum pname, GLint param )
{
	FS_FPrintf( glw_state.log_fp, "glTexEnvi( 0x%x, 0x%x, 0x%x )\n", target, pname, param );
	dllTexEnvi( target, pname, param );
}

static void logTexEnviv( GLenum target, GLenum pname, const GLint *params )
{
	FS_FPrintf( glw_state.log_fp, "glTexEnviv\n" );
	dllTexEnviv( target, pname, params );
}

static void logTexGend( GLenum coord, GLenum pname, GLdouble param )
{
	FS_FPrintf( glw_state.log_fp, "glTexGend\n" );
	dllTexGend( coord, pname, param );
}

static void logTexGendv( GLenum coord, GLenum pname, const GLdouble *params )
{
	FS_FPrintf( glw_state.log_fp, "glTexGendv\n" );
	dllTexGendv( coord, pname, params );
}

static void logTexGenf( GLenum coord, GLenum pname, GLfloat param )
{
	FS_FPrintf( glw_state.log_fp, "glTexGenf\n" );
	dllTexGenf( coord, pname, param );
}

static void logTexGenfv( GLenum coord, GLenum pname, const GLfloat *params )
{
	FS_FPrintf( glw_state.log_fp, "glTexGenfv\n" );
	dllTexGenfv( coord, pname, params );
}

static void logTexGeni( GLenum coord, GLenum pname, GLint param )
{
	FS_FPrintf( glw_state.log_fp, "glTexGeni\n" );
	dllTexGeni( coord, pname, param );
}

static void logTexGeniv( GLenum coord, GLenum pname, const GLint *params )
{
	FS_FPrintf( glw_state.log_fp, "glTexGeniv\n" );
	dllTexGeniv( coord, pname, params );
}

static void logTexImage1D( GLenum target, GLint level, GLint internalformat, GLsizei width, GLint border, GLenum format, GLenum type, const void *pixels )
{
	FS_FPrintf( glw_state.log_fp, "glTexImage1D\n" );
	dllTexImage1D( target, level, internalformat, width, border, format, type, pixels );
}

static void logTexImage2D( GLenum target, GLint level, GLint internalformat, GLsizei width, GLsizei height, GLint border, GLenum format, GLenum type, const void *pixels )
{
	FS_FPrintf( glw_state.log_fp, "glTexImage2D\n" );
	dllTexImage2D( target, level, internalformat, width, height, border, format, type, pixels );
}

static void logTexParameterf( GLenum target, GLenum pname, GLfloat param )
{
	FS_FPrintf( glw_state.log_fp, "glTexParameterf( 0x%x, 0x%x, %f )\n", target, pname, param );
	dllTexParameterf( target, pname, param );
}

static void logTexParameterfv( GLenum target, GLenum pname, const GLfloat *params )
{
	FS_FPrintf( glw_state.log_fp, "glTexParameterfv\n" );
	dllTexParameterfv( target, pname, params );
}

static void logTexParameteri( GLenum target, GLenum pname, GLint param )
{
	FS_FPrintf( glw_state.log_fp, "glTexParameteri( 0x%x, 0x%x, 0x%x )\n", target, pname, param );
	dllTexParameteri( target, pname, param );
}

static void logTexParameteriv( GLenum target, GLenum pname, const GLint *params )
{
	FS_FPrintf( glw_state.log_fp, "glTexParameteriv\n" );
	dllTexParameteriv( target, pname, params );
}

static void logTexSubImage1D( GLenum target, GLint level, GLint xoffset, GLsizei width, GLenum format, GLenum type, const void *pixels )
{
	FS_FPrintf( glw_state.log_fp, "glTexSubImage1D\n" );
	dllTexSubImage1D( target, level, xoffset, width, format, type, pixels );
}

static void logTexSubImage2D( GLenum target, GLint level, GLint xoffset, GLint yoffset, GLsizei width, GLsizei height, GLenum format, GLenum type, const void *pixels )
{
	FS_FPrintf( glw_state.log_fp, "glTexSubImage2D\n" );
	dllTexSubImage2D( target, level, xoffset, yoffset, width, height, format, type, pixels );
}

static void logTranslated( GLdouble x, GLdouble y, GLdouble z )
{
	FS_FPrintf( glw_state.log_fp, "glTranslated\n" );
	dllTranslated( x, y, z );
}

static void logTranslatef( GLfloat x, GLfloat y, GLfloat z )
{
	FS_FPrintf( glw_state.log_fp, "glTranslatef\n" );
	dllTranslatef( x, y, z );
}

static void logVertex2d( GLdouble x, GLdouble y )
{
	FS_FPrintf( glw_state.log_fp, "glVertex2d\n" );
	dllVertex2d( x, y );
}

static void logVertex2dv( const GLdouble *v )
{
	FS_FPrintf( glw_state.log_fp, "glVertex2dv\n" );
	dllVertex2dv( v );
}

static void logVertex2f( GLfloat x, GLfloat y )
{
	FS_FPrintf( glw_state.log_fp, "glVertex2f\n" );
	dllVertex2f( x, y );
}

static void logVertex2fv( const GLfloat *v )
{
	FS_FPrintf( glw_state.log_fp, "glVertex2fv\n" );
	dllVertex2fv( v );
}

static void logVertex2i( GLint x, GLint y )
{
	FS_FPrintf( glw_state.log_fp, "glVertex2i\n" );
	dllVertex2i( x, y );
}

static void logVertex2iv( const GLint *v )
{
	FS_FPrintf( glw_state.log_fp, "glVertex2iv\n" );
	dllVertex2iv( v );
}

static void logVertex2s( GLshort x, GLshort y )
{
	FS_FPrintf( glw_state.log_fp, "glVertex2s\n" );
	dllVertex2s( x, y );
}

static void logVertex2sv( const GLshort *v )
{
	FS_FPrintf( glw_state.log_fp, "glVertex2sv\n" );
	dllVertex2sv( v );
}

static void logVertex3d( GLdouble x, GLdouble y, GLdouble z )
{
	FS_FPrintf( glw_state.log_fp, "glVertex3d\n" );
	dllVertex3d( x, y, z );
}

static void logVertex3dv( const GLdouble *v )
{
	FS_FPrintf( glw_state.log_fp, "glVertex3dv\n" );
	dllVertex3dv( v );
}

static void logVertex3f( GLfloat x, GLfloat y, GLfloat z )
{
	FS_FPrintf( glw_state.log_fp, "glVertex3f\n" );
	dllVertex3f( x, y, z );
}

static void logVertex3fv( const GLfloat *v )
{
	FS_FPrintf( glw_state.log_fp, "glVertex3fv\n" );
	dllVertex3fv( v );
}

static void logVertex3i( GLint x, GLint y, GLint z )
{
	FS_FPrintf( glw_state.log_fp, "glVertex3i\n" );
	dllVertex3i( x, y, z );
}

static void logVertex3iv( const GLint *v )
{
	FS_FPrintf( glw_state.log_fp, "glVertex3iv\n" );
	dllVertex3iv( v );
}

static void logVertex3s( GLshort x, GLshort y, GLshort z )
{
	FS_FPrintf( glw_state.log_fp, "glVertex3s\n" );
	dllVertex3s( x, y, z );
}

static void logVertex3sv( const GLshort *v )
{
	FS_FPrintf( glw_state.log_fp, "glVertex3sv\n" );
	dllVertex3sv( v );
}

static void logVertex4d( GLdouble x, GLdouble y, GLdouble z, GLdouble w )
{
	FS_FPrintf( glw_state.log_fp, "glVertex4d\n" );
	dllVertex4d( x, y, z, w );
}

static void logVertex4dv( const GLdouble *v )
{
	FS_FPrintf( glw_state.log_fp, "glVertex4dv\n" );
	dllVertex4dv( v );
}

static void logVertex4f( GLfloat x, GLfloat y, GLfloat z, GLfloat w )
{
	FS_FPrintf( glw_state.log_fp, "glVertex4f\n" );
	dllVertex4f( x, y, z, w );
}

static void logVertex4fv( const GLfloat *v )
{
	FS_FPrintf( glw_state.log_fp, "glVertex4fv\n" );
	dllVertex4fv( v );
}

static void logVertex4i( GLint x, GLint y, GLint z, GLint w )
{
	FS_FPrintf( glw_state.log_fp, "glVertex4i\n" );
	dllVertex4i( x, y, z, w );
}

static void logVertex4iv( const GLint *v )
{
	FS_FPrintf( glw_state.log_fp, "glVertex4iv\n" );
	dllVertex4iv( v );
}

static void logVertex4s( GLshort x, GLshort y, GLshort z, GLshort w )
{
	FS_FPrintf( glw_state.log_fp, "glVertex4s\n" );
	dllVertex4s( x, y, z, w );
}

static void logVertex4sv( const GLshort *v )
{
	FS_FPrintf( glw_state.log_fp, "glVertex4sv\n" );
	dllVertex4sv( v );
}

static void logVertexPointer( GLint size, GLenum type, GLsizei stride, const void *pointer )
{
	FS_FPrintf( glw_state.log_fp, "glVertexPointer\n" );
	dllVertexPointer( size, type, stride, pointer );
}

static void logViewport( GLint x, GLint y, GLsizei width, GLsizei height )
{
	FS_FPrintf( glw_state.log_fp, "glViewport\n" );
	dllViewport( x, y, width, height );
}

void QGL_Shutdown( void )
{
	glw_state.hinstOpenGL = NULL;
	qglAccum = NULL;
	qglAlphaFunc = NULL;
	qglAreTexturesResident = NULL;
	qglArrayElement = NULL;
	qglBegin = NULL;
	qglBindTexture = NULL;
	qglBitmap = NULL;
	qglBlendFunc = NULL;
	qglCallList = NULL;
	qglCallLists = NULL;
	qglClear = NULL;
	qglClearAccum = NULL;
	qglClearColor = NULL;
	qglClearDepth = NULL;
	qglClearIndex = NULL;
	qglClearStencil = NULL;
	qglClipPlane = NULL;
	qglColor3b = NULL;
	qglColor3bv = NULL;
	qglColor3d = NULL;
	qglColor3dv = NULL;
	qglColor3f = NULL;
	qglColor3fv = NULL;
	qglColor3i = NULL;
	qglColor3iv = NULL;
	qglColor3s = NULL;
	qglColor3sv = NULL;
	qglColor3ub = NULL;
	qglColor3ubv = NULL;
	qglColor3ui = NULL;
	qglColor3uiv = NULL;
	qglColor3us = NULL;
	qglColor3usv = NULL;
	qglColor4b = NULL;
	qglColor4bv = NULL;
	qglColor4d = NULL;
	qglColor4dv = NULL;
	qglColor4f = NULL;
	qglColor4fv = NULL;
	qglColor4i = NULL;
	qglColor4iv = NULL;
	qglColor4s = NULL;
	qglColor4sv = NULL;
	qglColor4ub = NULL;
	qglColor4ubv = NULL;
	qglColor4ui = NULL;
	qglColor4uiv = NULL;
	qglColor4us = NULL;
	qglColor4usv = NULL;
	qglColorMask = NULL;
	qglColorMaterial = NULL;
	qglColorPointer = NULL;
	qglCopyPixels = NULL;
	qglCopyTexImage1D = NULL;
	qglCopyTexImage2D = NULL;
	qglCopyTexSubImage1D = NULL;
	qglCopyTexSubImage2D = NULL;
	qglCullFace = NULL;
	qglDeleteLists = NULL;
	qglDeleteTextures = NULL;
	qglDepthFunc = NULL;
	qglDepthMask = NULL;
	qglDepthRange = NULL;
	qglDisable = NULL;
	qglDisableClientState = NULL;
	qglDrawArrays = NULL;
	qglDrawBuffer = NULL;
	qglDrawElements = NULL;
	qglDrawPixels = NULL;
	qglEdgeFlag = NULL;
	qglEdgeFlagPointer = NULL;
	qglEdgeFlagv = NULL;
	qglEnable = NULL;
	qglEnableClientState = NULL;
	qglEnd = NULL;
	qglEndList = NULL;
	qglEvalCoord1d = NULL;
	qglEvalCoord1dv = NULL;
	qglEvalCoord1f = NULL;
	qglEvalCoord1fv = NULL;
	qglEvalCoord2d = NULL;
	qglEvalCoord2dv = NULL;
	qglEvalCoord2f = NULL;
	qglEvalCoord2fv = NULL;
	qglEvalMesh1 = NULL;
	qglEvalMesh2 = NULL;
	qglEvalPoint1 = NULL;
	qglEvalPoint2 = NULL;
	qglFeedbackBuffer = NULL;
	qglFinish = NULL;
	qglFlush = NULL;
	qglFogf = NULL;
	qglFogfv = NULL;
	qglFogi = NULL;
	qglFogiv = NULL;
	qglFrontFace = NULL;
	qglFrustum = NULL;
	qglGenLists = NULL;
	qglGenTextures = NULL;
	qglGetBooleanv = NULL;
	qglGetClipPlane = NULL;
	qglGetDoublev = NULL;
	qglGetError = NULL;
	qglGetFloatv = NULL;
	qglGetIntegerv = NULL;
	qglGetLightfv = NULL;
	qglGetLightiv = NULL;
	qglGetMapdv = NULL;
	qglGetMapfv = NULL;
	qglGetMapiv = NULL;
	qglGetMaterialfv = NULL;
	qglGetMaterialiv = NULL;
	qglGetPixelMapfv = NULL;
	qglGetPixelMapuiv = NULL;
	qglGetPixelMapusv = NULL;
	qglGetPointerv = NULL;
	qglGetPolygonStipple = NULL;
	qglGetString = NULL;
	qglGetTexEnvfv = NULL;
	qglGetTexEnviv = NULL;
	qglGetTexGendv = NULL;
	qglGetTexGenfv = NULL;
	qglGetTexGeniv = NULL;
	qglGetTexImage = NULL;
	qglGetTexLevelParameterfv = NULL;
	qglGetTexLevelParameteriv = NULL;
	qglGetTexParameterfv = NULL;
	qglGetTexParameteriv = NULL;
	qglHint = NULL;
	qglIndexMask = NULL;
	qglIndexPointer = NULL;
	qglIndexd = NULL;
	qglIndexdv = NULL;
	qglIndexf = NULL;
	qglIndexfv = NULL;
	qglIndexi = NULL;
	qglIndexiv = NULL;
	qglIndexs = NULL;
	qglIndexsv = NULL;
	qglIndexub = NULL;
	qglIndexubv = NULL;
	qglInitNames = NULL;
	qglInterleavedArrays = NULL;
	qglIsEnabled = NULL;
	qglIsList = NULL;
	qglIsTexture = NULL;
	qglLightModelf = NULL;
	qglLightModelfv = NULL;
	qglLightModeli = NULL;
	qglLightModeliv = NULL;
	qglLightf = NULL;
	qglLightfv = NULL;
	qglLighti = NULL;
	qglLightiv = NULL;
	qglLineStipple = NULL;
	qglLineWidth = NULL;
	qglListBase = NULL;
	qglLoadIdentity = NULL;
	qglLoadMatrixd = NULL;
	qglLoadMatrixf = NULL;
	qglLoadName = NULL;
	qglLogicOp = NULL;
	qglMap1d = NULL;
	qglMap1f = NULL;
	qglMap2d = NULL;
	qglMap2f = NULL;
	qglMapGrid1d = NULL;
	qglMapGrid1f = NULL;
	qglMapGrid2d = NULL;
	qglMapGrid2f = NULL;
	qglMaterialf = NULL;
	qglMaterialfv = NULL;
	qglMateriali = NULL;
	qglMaterialiv = NULL;
	qglMatrixMode = NULL;
	qglMultMatrixd = NULL;
	qglMultMatrixf = NULL;
	qglNewList = NULL;
	qglNormal3b = NULL;
	qglNormal3bv = NULL;
	qglNormal3d = NULL;
	qglNormal3dv = NULL;
	qglNormal3f = NULL;
	qglNormal3fv = NULL;
	qglNormal3i = NULL;
	qglNormal3iv = NULL;
	qglNormal3s = NULL;
	qglNormal3sv = NULL;
	qglNormalPointer = NULL;
	qglOrtho = NULL;
	qglPassThrough = NULL;
	qglPixelMapfv = NULL;
	qglPixelMapuiv = NULL;
	qglPixelMapusv = NULL;
	qglPixelStoref = NULL;
	qglPixelStorei = NULL;
	qglPixelTransferf = NULL;
	qglPixelTransferi = NULL;
	qglPixelZoom = NULL;
	qglPointSize = NULL;
	qglPolygonMode = NULL;
	qglPolygonOffset = NULL;
	qglPolygonStipple = NULL;
	qglPopAttrib = NULL;
	qglPopClientAttrib = NULL;
	qglPopMatrix = NULL;
	qglPopName = NULL;
	qglPrioritizeTextures = NULL;
	qglPushAttrib = NULL;
	qglPushClientAttrib = NULL;
	qglPushMatrix = NULL;
	qglPushName = NULL;
	qglRasterPos2d = NULL;
	qglRasterPos2dv = NULL;
	qglRasterPos2f = NULL;
	qglRasterPos2fv = NULL;
	qglRasterPos2i = NULL;
	qglRasterPos2iv = NULL;
	qglRasterPos2s = NULL;
	qglRasterPos2sv = NULL;
	qglRasterPos3d = NULL;
	qglRasterPos3dv = NULL;
	qglRasterPos3f = NULL;
	qglRasterPos3fv = NULL;
	qglRasterPos3i = NULL;
	qglRasterPos3iv = NULL;
	qglRasterPos3s = NULL;
	qglRasterPos3sv = NULL;
	qglRasterPos4d = NULL;
	qglRasterPos4dv = NULL;
	qglRasterPos4f = NULL;
	qglRasterPos4fv = NULL;
	qglRasterPos4i = NULL;
	qglRasterPos4iv = NULL;
	qglRasterPos4s = NULL;
	qglRasterPos4sv = NULL;
	qglReadBuffer = NULL;
	qglReadPixels = NULL;
	qglRectd = NULL;
	qglRectdv = NULL;
	qglRectf = NULL;
	qglRectfv = NULL;
	qglRecti = NULL;
	qglRectiv = NULL;
	qglRects = NULL;
	qglRectsv = NULL;
	qglRenderMode = NULL;
	qglRotated = NULL;
	qglRotatef = NULL;
	qglScaled = NULL;
	qglScalef = NULL;
	qglScissor = NULL;
	qglSelectBuffer = NULL;
	qglShadeModel = NULL;
	qglStencilFunc = NULL;
	qglStencilMask = NULL;
	qglStencilOp = NULL;
	qglTexCoord1d = NULL;
	qglTexCoord1dv = NULL;
	qglTexCoord1f = NULL;
	qglTexCoord1fv = NULL;
	qglTexCoord1i = NULL;
	qglTexCoord1iv = NULL;
	qglTexCoord1s = NULL;
	qglTexCoord1sv = NULL;
	qglTexCoord2d = NULL;
	qglTexCoord2dv = NULL;
	qglTexCoord2f = NULL;
	qglTexCoord2fv = NULL;
	qglTexCoord2i = NULL;
	qglTexCoord2iv = NULL;
	qglTexCoord2s = NULL;
	qglTexCoord2sv = NULL;
	qglTexCoord3d = NULL;
	qglTexCoord3dv = NULL;
	qglTexCoord3f = NULL;
	qglTexCoord3fv = NULL;
	qglTexCoord3i = NULL;
	qglTexCoord3iv = NULL;
	qglTexCoord3s = NULL;
	qglTexCoord3sv = NULL;
	qglTexCoord4d = NULL;
	qglTexCoord4dv = NULL;
	qglTexCoord4f = NULL;
	qglTexCoord4fv = NULL;
	qglTexCoord4i = NULL;
	qglTexCoord4iv = NULL;
	qglTexCoord4s = NULL;
	qglTexCoord4sv = NULL;
	qglTexCoordPointer = NULL;
	qglTexEnvf = NULL;
	qglTexEnvfv = NULL;
	qglTexEnvi = NULL;
	qglTexEnviv = NULL;
	qglTexGend = NULL;
	qglTexGendv = NULL;
	qglTexGenf = NULL;
	qglTexGenfv = NULL;
	qglTexGeni = NULL;
	qglTexGeniv = NULL;
	qglTexImage1D = NULL;
	qglTexImage2D = NULL;
	qglTexParameterf = NULL;
	qglTexParameterfv = NULL;
	qglTexParameteri = NULL;
	qglTexParameteriv = NULL;
	qglTexSubImage1D = NULL;
	qglTexSubImage2D = NULL;
	qglTranslated = NULL;
	qglTranslatef = NULL;
	qglVertex2d = NULL;
	qglVertex2dv = NULL;
	qglVertex2f = NULL;
	qglVertex2fv = NULL;
	qglVertex2i = NULL;
	qglVertex2iv = NULL;
	qglVertex2s = NULL;
	qglVertex2sv = NULL;
	qglVertex3d = NULL;
	qglVertex3dv = NULL;
	qglVertex3f = NULL;
	qglVertex3fv = NULL;
	qglVertex3i = NULL;
	qglVertex3iv = NULL;
	qglVertex3s = NULL;
	qglVertex3sv = NULL;
	qglVertex4d = NULL;
	qglVertex4dv = NULL;
	qglVertex4f = NULL;
	qglVertex4fv = NULL;
	qglVertex4i = NULL;
	qglVertex4iv = NULL;
	qglVertex4s = NULL;
	qglVertex4sv = NULL;
	qglVertexPointer = NULL;
	qglViewport = NULL;
	qglCreateShader = NULL;
	qglDeleteShader = NULL;
	qglShaderSource = NULL;
	qglGetProgramiv = NULL;
	qglGetProgramInfoLog = NULL;
	qglAttachShader = NULL;
	qglLinkProgram = NULL;
	qglCreateProgram = NULL;
	qglDeleteProgram = NULL;
	qglUseProgram = NULL;
	qglCompileShader = NULL;
	qglGetShaderiv = NULL;
	qglGetShaderInfoLog = NULL;
	qglGetUniformLocation = NULL;
	qglUniform1ui = NULL;
	qwglSwapBuffers = NULL;
}

HINSTANCE QGL_Init( const char *pdllname, const char *pszCmdLine )
{
	glw_state.hinstOpenGL = (HINSTANCE)1;
	qglAccum = dllAccum = SDL_GL_GetProcAddress( "glAccum" );
	qglAlphaFunc = dllAlphaFunc = SDL_GL_GetProcAddress( "glAlphaFunc" );
	qglAreTexturesResident = dllAreTexturesResident = SDL_GL_GetProcAddress( "glAreTexturesResident" );
	qglArrayElement = dllArrayElement = SDL_GL_GetProcAddress( "glArrayElement" );
	qglBegin = dllBegin = SDL_GL_GetProcAddress( "glBegin" );
	qglBindTexture = dllBindTexture = SDL_GL_GetProcAddress( "glBindTexture" );
	qglBitmap = dllBitmap = SDL_GL_GetProcAddress( "glBitmap" );
	qglBlendFunc = dllBlendFunc = SDL_GL_GetProcAddress( "glBlendFunc" );
	qglCallList = dllCallList = SDL_GL_GetProcAddress( "glCallList" );
	qglCallLists = dllCallLists = SDL_GL_GetProcAddress( "glCallLists" );
	qglClear = dllClear = SDL_GL_GetProcAddress( "glClear" );
	qglClearAccum = dllClearAccum = SDL_GL_GetProcAddress( "glClearAccum" );
	qglClearColor = dllClearColor = SDL_GL_GetProcAddress( "glClearColor" );
	qglClearDepth = dllClearDepth = SDL_GL_GetProcAddress( "glClearDepth" );
	qglClearIndex = dllClearIndex = SDL_GL_GetProcAddress( "glClearIndex" );
	qglClearStencil = dllClearStencil = SDL_GL_GetProcAddress( "glClearStencil" );
	qglClipPlane = dllClipPlane = SDL_GL_GetProcAddress( "glClipPlane" );
	qglColor3b = dllColor3b = SDL_GL_GetProcAddress( "glColor3b" );
	qglColor3bv = dllColor3bv = SDL_GL_GetProcAddress( "glColor3bv" );
	qglColor3d = dllColor3d = SDL_GL_GetProcAddress( "glColor3d" );
	qglColor3dv = dllColor3dv = SDL_GL_GetProcAddress( "glColor3dv" );
	qglColor3f = dllColor3f = SDL_GL_GetProcAddress( "glColor3f" );
	qglColor3fv = dllColor3fv = SDL_GL_GetProcAddress( "glColor3fv" );
	qglColor3i = dllColor3i = SDL_GL_GetProcAddress( "glColor3i" );
	qglColor3iv = dllColor3iv = SDL_GL_GetProcAddress( "glColor3iv" );
	qglColor3s = dllColor3s = SDL_GL_GetProcAddress( "glColor3s" );
	qglColor3sv = dllColor3sv = SDL_GL_GetProcAddress( "glColor3sv" );
	qglColor3ub = dllColor3ub = SDL_GL_GetProcAddress( "glColor3ub" );
	qglColor3ubv = dllColor3ubv = SDL_GL_GetProcAddress( "glColor3ubv" );
	qglColor3ui = dllColor3ui = SDL_GL_GetProcAddress( "glColor3ui" );
	qglColor3uiv = dllColor3uiv = SDL_GL_GetProcAddress( "glColor3uiv" );
	qglColor3us = dllColor3us = SDL_GL_GetProcAddress( "glColor3us" );
	qglColor3usv = dllColor3usv = SDL_GL_GetProcAddress( "glColor3usv" );
	qglColor4b = dllColor4b = SDL_GL_GetProcAddress( "glColor4b" );
	qglColor4bv = dllColor4bv = SDL_GL_GetProcAddress( "glColor4bv" );
	qglColor4d = dllColor4d = SDL_GL_GetProcAddress( "glColor4d" );
	qglColor4dv = dllColor4dv = SDL_GL_GetProcAddress( "glColor4dv" );
	qglColor4f = dllColor4f = SDL_GL_GetProcAddress( "glColor4f" );
	qglColor4fv = dllColor4fv = SDL_GL_GetProcAddress( "glColor4fv" );
	qglColor4i = dllColor4i = SDL_GL_GetProcAddress( "glColor4i" );
	qglColor4iv = dllColor4iv = SDL_GL_GetProcAddress( "glColor4iv" );
	qglColor4s = dllColor4s = SDL_GL_GetProcAddress( "glColor4s" );
	qglColor4sv = dllColor4sv = SDL_GL_GetProcAddress( "glColor4sv" );
	qglColor4ub = dllColor4ub = SDL_GL_GetProcAddress( "glColor4ub" );
	qglColor4ubv = dllColor4ubv = SDL_GL_GetProcAddress( "glColor4ubv" );
	qglColor4ui = dllColor4ui = SDL_GL_GetProcAddress( "glColor4ui" );
	qglColor4uiv = dllColor4uiv = SDL_GL_GetProcAddress( "glColor4uiv" );
	qglColor4us = dllColor4us = SDL_GL_GetProcAddress( "glColor4us" );
	qglColor4usv = dllColor4usv = SDL_GL_GetProcAddress( "glColor4usv" );
	qglColorMask = dllColorMask = SDL_GL_GetProcAddress( "glColorMask" );
	qglColorMaterial = dllColorMaterial = SDL_GL_GetProcAddress( "glColorMaterial" );
	qglColorPointer = dllColorPointer = SDL_GL_GetProcAddress( "glColorPointer" );
	qglCopyPixels = dllCopyPixels = SDL_GL_GetProcAddress( "glCopyPixels" );
	qglCopyTexImage1D = dllCopyTexImage1D = SDL_GL_GetProcAddress( "glCopyTexImage1D" );
	qglCopyTexImage2D = dllCopyTexImage2D = SDL_GL_GetProcAddress( "glCopyTexImage2D" );
	qglCopyTexSubImage1D = dllCopyTexSubImage1D = SDL_GL_GetProcAddress( "glCopyTexSubImage1D" );
	qglCopyTexSubImage2D = dllCopyTexSubImage2D = SDL_GL_GetProcAddress( "glCopyTexSubImage2D" );
	qglCullFace = dllCullFace = SDL_GL_GetProcAddress( "glCullFace" );
	qglDeleteLists = dllDeleteLists = SDL_GL_GetProcAddress( "glDeleteLists" );
	qglDeleteTextures = dllDeleteTextures = SDL_GL_GetProcAddress( "glDeleteTextures" );
	qglDepthFunc = dllDepthFunc = SDL_GL_GetProcAddress( "glDepthFunc" );
	qglDepthMask = dllDepthMask = SDL_GL_GetProcAddress( "glDepthMask" );
	qglDepthRange = dllDepthRange = SDL_GL_GetProcAddress( "glDepthRange" );
	qglDisable = dllDisable = SDL_GL_GetProcAddress( "glDisable" );
	qglDisableClientState = dllDisableClientState = SDL_GL_GetProcAddress( "glDisableClientState" );
	qglDrawArrays = dllDrawArrays = SDL_GL_GetProcAddress( "glDrawArrays" );
	qglDrawBuffer = dllDrawBuffer = SDL_GL_GetProcAddress( "glDrawBuffer" );
	qglDrawElements = dllDrawElements = SDL_GL_GetProcAddress( "glDrawElements" );
	qglDrawPixels = dllDrawPixels = SDL_GL_GetProcAddress( "glDrawPixels" );
	qglEdgeFlag = dllEdgeFlag = SDL_GL_GetProcAddress( "glEdgeFlag" );
	qglEdgeFlagPointer = dllEdgeFlagPointer = SDL_GL_GetProcAddress( "glEdgeFlagPointer" );
	qglEdgeFlagv = dllEdgeFlagv = SDL_GL_GetProcAddress( "glEdgeFlagv" );
	qglEnable = dllEnable = SDL_GL_GetProcAddress( "glEnable" );
	qglEnableClientState = dllEnableClientState = SDL_GL_GetProcAddress( "glEnableClientState" );
	qglEnd = dllEnd = SDL_GL_GetProcAddress( "glEnd" );
	qglEndList = dllEndList = SDL_GL_GetProcAddress( "glEndList" );
	qglEvalCoord1d = dllEvalCoord1d = SDL_GL_GetProcAddress( "glEvalCoord1d" );
	qglEvalCoord1dv = dllEvalCoord1dv = SDL_GL_GetProcAddress( "glEvalCoord1dv" );
	qglEvalCoord1f = dllEvalCoord1f = SDL_GL_GetProcAddress( "glEvalCoord1f" );
	qglEvalCoord1fv = dllEvalCoord1fv = SDL_GL_GetProcAddress( "glEvalCoord1fv" );
	qglEvalCoord2d = dllEvalCoord2d = SDL_GL_GetProcAddress( "glEvalCoord2d" );
	qglEvalCoord2dv = dllEvalCoord2dv = SDL_GL_GetProcAddress( "glEvalCoord2dv" );
	qglEvalCoord2f = dllEvalCoord2f = SDL_GL_GetProcAddress( "glEvalCoord2f" );
	qglEvalCoord2fv = dllEvalCoord2fv = SDL_GL_GetProcAddress( "glEvalCoord2fv" );
	qglEvalMesh1 = dllEvalMesh1 = SDL_GL_GetProcAddress( "glEvalMesh1" );
	qglEvalMesh2 = dllEvalMesh2 = SDL_GL_GetProcAddress( "glEvalMesh2" );
	qglEvalPoint1 = dllEvalPoint1 = SDL_GL_GetProcAddress( "glEvalPoint1" );
	qglEvalPoint2 = dllEvalPoint2 = SDL_GL_GetProcAddress( "glEvalPoint2" );
	qglFeedbackBuffer = dllFeedbackBuffer = SDL_GL_GetProcAddress( "glFeedbackBuffer" );
	qglFinish = dllFinish = SDL_GL_GetProcAddress( "glFinish" );
	qglFlush = dllFlush = SDL_GL_GetProcAddress( "glFlush" );
	qglFogf = dllFogf = SDL_GL_GetProcAddress( "glFogf" );
	qglFogfv = dllFogfv = SDL_GL_GetProcAddress( "glFogfv" );
	qglFogi = dllFogi = SDL_GL_GetProcAddress( "glFogi" );
	qglFogiv = dllFogiv = SDL_GL_GetProcAddress( "glFogiv" );
	qglFrontFace = dllFrontFace = SDL_GL_GetProcAddress( "glFrontFace" );
	qglFrustum = dllFrustum = SDL_GL_GetProcAddress( "glFrustum" );
	qglGenLists = dllGenLists = SDL_GL_GetProcAddress( "glGenLists" );
	qglGenTextures = dllGenTextures = SDL_GL_GetProcAddress( "glGenTextures" );
	qglGetBooleanv = dllGetBooleanv = SDL_GL_GetProcAddress( "glGetBooleanv" );
	qglGetClipPlane = dllGetClipPlane = SDL_GL_GetProcAddress( "glGetClipPlane" );
	qglGetDoublev = dllGetDoublev = SDL_GL_GetProcAddress( "glGetDoublev" );
	qglGetError = dllGetError = SDL_GL_GetProcAddress( "glGetError" );
	qglGetFloatv = dllGetFloatv = SDL_GL_GetProcAddress( "glGetFloatv" );
	qglGetIntegerv = dllGetIntegerv = SDL_GL_GetProcAddress( "glGetIntegerv" );
	qglGetLightfv = dllGetLightfv = SDL_GL_GetProcAddress( "glGetLightfv" );
	qglGetLightiv = dllGetLightiv = SDL_GL_GetProcAddress( "glGetLightiv" );
	qglGetMapdv = dllGetMapdv = SDL_GL_GetProcAddress( "glGetMapdv" );
	qglGetMapfv = dllGetMapfv = SDL_GL_GetProcAddress( "glGetMapfv" );
	qglGetMapiv = dllGetMapiv = SDL_GL_GetProcAddress( "glGetMapiv" );
	qglGetMaterialfv = dllGetMaterialfv = SDL_GL_GetProcAddress( "glGetMaterialfv" );
	qglGetMaterialiv = dllGetMaterialiv = SDL_GL_GetProcAddress( "glGetMaterialiv" );
	qglGetPixelMapfv = dllGetPixelMapfv = SDL_GL_GetProcAddress( "glGetPixelMapfv" );
	qglGetPixelMapuiv = dllGetPixelMapuiv = SDL_GL_GetProcAddress( "glGetPixelMapuiv" );
	qglGetPixelMapusv = dllGetPixelMapusv = SDL_GL_GetProcAddress( "glGetPixelMapusv" );
	qglGetPointerv = dllGetPointerv = SDL_GL_GetProcAddress( "glGetPointerv" );
	qglGetPolygonStipple = dllGetPolygonStipple = SDL_GL_GetProcAddress( "glGetPolygonStipple" );
	qglGetString = dllGetString = SDL_GL_GetProcAddress( "glGetString" );
	qglGetTexEnvfv = dllGetTexEnvfv = SDL_GL_GetProcAddress( "glGetTexEnvfv" );
	qglGetTexEnviv = dllGetTexEnviv = SDL_GL_GetProcAddress( "glGetTexEnviv" );
	qglGetTexGendv = dllGetTexGendv = SDL_GL_GetProcAddress( "glGetTexGendv" );
	qglGetTexGenfv = dllGetTexGenfv = SDL_GL_GetProcAddress( "glGetTexGenfv" );
	qglGetTexGeniv = dllGetTexGeniv = SDL_GL_GetProcAddress( "glGetTexGeniv" );
	qglGetTexImage = dllGetTexImage = SDL_GL_GetProcAddress( "glGetTexImage" );
	// Preserve both original lookup strings, including the missing Tex.
	qglGetTexLevelParameterfv = dllGetTexLevelParameterfv = SDL_GL_GetProcAddress( "glGetLevelParameterfv" );
	qglGetTexLevelParameteriv = dllGetTexLevelParameteriv = SDL_GL_GetProcAddress( "glGetLevelParameteriv" );
	qglGetTexParameterfv = dllGetTexParameterfv = SDL_GL_GetProcAddress( "glGetTexParameterfv" );
	qglGetTexParameteriv = dllGetTexParameteriv = SDL_GL_GetProcAddress( "glGetTexParameteriv" );
	qglHint = dllHint = SDL_GL_GetProcAddress( "glHint" );
	qglIndexMask = dllIndexMask = SDL_GL_GetProcAddress( "glIndexMask" );
	qglIndexPointer = dllIndexPointer = SDL_GL_GetProcAddress( "glIndexPointer" );
	qglIndexd = dllIndexd = SDL_GL_GetProcAddress( "glIndexd" );
	qglIndexdv = dllIndexdv = SDL_GL_GetProcAddress( "glIndexdv" );
	qglIndexf = dllIndexf = SDL_GL_GetProcAddress( "glIndexf" );
	qglIndexfv = dllIndexfv = SDL_GL_GetProcAddress( "glIndexfv" );
	qglIndexi = dllIndexi = SDL_GL_GetProcAddress( "glIndexi" );
	qglIndexiv = dllIndexiv = SDL_GL_GetProcAddress( "glIndexiv" );
	qglIndexs = dllIndexs = SDL_GL_GetProcAddress( "glIndexs" );
	qglIndexsv = dllIndexsv = SDL_GL_GetProcAddress( "glIndexsv" );
	qglIndexub = dllIndexub = SDL_GL_GetProcAddress( "glIndexub" );
	qglIndexubv = dllIndexubv = SDL_GL_GetProcAddress( "glIndexubv" );
	qglInitNames = dllInitNames = SDL_GL_GetProcAddress( "glInitNames" );
	qglInterleavedArrays = dllInterleavedArrays = SDL_GL_GetProcAddress( "glInterleavedArrays" );
	qglIsEnabled = dllIsEnabled = SDL_GL_GetProcAddress( "glIsEnabled" );
	qglIsList = dllIsList = SDL_GL_GetProcAddress( "glIsList" );
	qglIsTexture = dllIsTexture = SDL_GL_GetProcAddress( "glIsTexture" );
	qglLightModelf = dllLightModelf = SDL_GL_GetProcAddress( "glLightModelf" );
	qglLightModelfv = dllLightModelfv = SDL_GL_GetProcAddress( "glLightModelfv" );
	qglLightModeli = dllLightModeli = SDL_GL_GetProcAddress( "glLightModeli" );
	qglLightModeliv = dllLightModeliv = SDL_GL_GetProcAddress( "glLightModeliv" );
	qglLightf = dllLightf = SDL_GL_GetProcAddress( "glLightf" );
	qglLightfv = dllLightfv = SDL_GL_GetProcAddress( "glLightfv" );
	qglLighti = dllLighti = SDL_GL_GetProcAddress( "glLighti" );
	qglLightiv = dllLightiv = SDL_GL_GetProcAddress( "glLightiv" );
	qglLineStipple = dllLineStipple = SDL_GL_GetProcAddress( "glLineStipple" );
	qglLineWidth = dllLineWidth = SDL_GL_GetProcAddress( "glLineWidth" );
	qglListBase = dllListBase = SDL_GL_GetProcAddress( "glListBase" );
	qglLoadIdentity = dllLoadIdentity = SDL_GL_GetProcAddress( "glLoadIdentity" );
	qglLoadMatrixd = dllLoadMatrixd = SDL_GL_GetProcAddress( "glLoadMatrixd" );
	qglLoadMatrixf = dllLoadMatrixf = SDL_GL_GetProcAddress( "glLoadMatrixf" );
	qglLoadName = dllLoadName = SDL_GL_GetProcAddress( "glLoadName" );
	qglLogicOp = dllLogicOp = SDL_GL_GetProcAddress( "glLogicOp" );
	qglMap1d = dllMap1d = SDL_GL_GetProcAddress( "glMap1d" );
	qglMap1f = dllMap1f = SDL_GL_GetProcAddress( "glMap1f" );
	qglMap2d = dllMap2d = SDL_GL_GetProcAddress( "glMap2d" );
	qglMap2f = dllMap2f = SDL_GL_GetProcAddress( "glMap2f" );
	qglMapGrid1d = dllMapGrid1d = SDL_GL_GetProcAddress( "glMapGrid1d" );
	qglMapGrid1f = dllMapGrid1f = SDL_GL_GetProcAddress( "glMapGrid1f" );
	qglMapGrid2d = dllMapGrid2d = SDL_GL_GetProcAddress( "glMapGrid2d" );
	qglMapGrid2f = dllMapGrid2f = SDL_GL_GetProcAddress( "glMapGrid2f" );
	qglMaterialf = dllMaterialf = SDL_GL_GetProcAddress( "glMaterialf" );
	qglMaterialfv = dllMaterialfv = SDL_GL_GetProcAddress( "glMaterialfv" );
	qglMateriali = dllMateriali = SDL_GL_GetProcAddress( "glMateriali" );
	qglMaterialiv = dllMaterialiv = SDL_GL_GetProcAddress( "glMaterialiv" );
	qglMatrixMode = dllMatrixMode = SDL_GL_GetProcAddress( "glMatrixMode" );
	qglMultMatrixd = dllMultMatrixd = SDL_GL_GetProcAddress( "glMultMatrixd" );
	qglMultMatrixf = dllMultMatrixf = SDL_GL_GetProcAddress( "glMultMatrixf" );
	qglNewList = dllNewList = SDL_GL_GetProcAddress( "glNewList" );
	qglNormal3b = dllNormal3b = SDL_GL_GetProcAddress( "glNormal3b" );
	qglNormal3bv = dllNormal3bv = SDL_GL_GetProcAddress( "glNormal3bv" );
	qglNormal3d = dllNormal3d = SDL_GL_GetProcAddress( "glNormal3d" );
	qglNormal3dv = dllNormal3dv = SDL_GL_GetProcAddress( "glNormal3dv" );
	qglNormal3f = dllNormal3f = SDL_GL_GetProcAddress( "glNormal3f" );
	qglNormal3fv = dllNormal3fv = SDL_GL_GetProcAddress( "glNormal3fv" );
	qglNormal3i = dllNormal3i = SDL_GL_GetProcAddress( "glNormal3i" );
	qglNormal3iv = dllNormal3iv = SDL_GL_GetProcAddress( "glNormal3iv" );
	qglNormal3s = dllNormal3s = SDL_GL_GetProcAddress( "glNormal3s" );
	qglNormal3sv = dllNormal3sv = SDL_GL_GetProcAddress( "glNormal3sv" );
	qglNormalPointer = dllNormalPointer = SDL_GL_GetProcAddress( "glNormalPointer" );
	qglOrtho = dllOrtho = SDL_GL_GetProcAddress( "glOrtho" );
	qglPassThrough = dllPassThrough = SDL_GL_GetProcAddress( "glPassThrough" );
	qglPixelMapfv = dllPixelMapfv = SDL_GL_GetProcAddress( "glPixelMapfv" );
	qglPixelMapuiv = dllPixelMapuiv = SDL_GL_GetProcAddress( "glPixelMapuiv" );
	qglPixelMapusv = dllPixelMapusv = SDL_GL_GetProcAddress( "glPixelMapusv" );
	qglPixelStoref = dllPixelStoref = SDL_GL_GetProcAddress( "glPixelStoref" );
	qglPixelStorei = dllPixelStorei = SDL_GL_GetProcAddress( "glPixelStorei" );
	qglPixelTransferf = dllPixelTransferf = SDL_GL_GetProcAddress( "glPixelTransferf" );
	qglPixelTransferi = dllPixelTransferi = SDL_GL_GetProcAddress( "glPixelTransferi" );
	qglPixelZoom = dllPixelZoom = SDL_GL_GetProcAddress( "glPixelZoom" );
	qglPointSize = dllPointSize = SDL_GL_GetProcAddress( "glPointSize" );
	qglPolygonMode = dllPolygonMode = SDL_GL_GetProcAddress( "glPolygonMode" );
	qglPolygonOffset = dllPolygonOffset = SDL_GL_GetProcAddress( "glPolygonOffset" );
	qglPolygonStipple = dllPolygonStipple = SDL_GL_GetProcAddress( "glPolygonStipple" );
	qglPopAttrib = dllPopAttrib = SDL_GL_GetProcAddress( "glPopAttrib" );
	qglPopClientAttrib = dllPopClientAttrib = SDL_GL_GetProcAddress( "glPopClientAttrib" );
	qglPopMatrix = dllPopMatrix = SDL_GL_GetProcAddress( "glPopMatrix" );
	qglPopName = dllPopName = SDL_GL_GetProcAddress( "glPopName" );
	qglPrioritizeTextures = dllPrioritizeTextures = SDL_GL_GetProcAddress( "glPrioritizeTextures" );
	qglPushAttrib = dllPushAttrib = SDL_GL_GetProcAddress( "glPushAttrib" );
	qglPushClientAttrib = dllPushClientAttrib = SDL_GL_GetProcAddress( "glPushClientAttrib" );
	qglPushMatrix = dllPushMatrix = SDL_GL_GetProcAddress( "glPushMatrix" );
	qglPushName = dllPushName = SDL_GL_GetProcAddress( "glPushName" );
	qglRasterPos2d = dllRasterPos2d = SDL_GL_GetProcAddress( "glRasterPos2d" );
	qglRasterPos2dv = dllRasterPos2dv = SDL_GL_GetProcAddress( "glRasterPos2dv" );
	qglRasterPos2f = dllRasterPos2f = SDL_GL_GetProcAddress( "glRasterPos2f" );
	qglRasterPos2fv = dllRasterPos2fv = SDL_GL_GetProcAddress( "glRasterPos2fv" );
	qglRasterPos2i = dllRasterPos2i = SDL_GL_GetProcAddress( "glRasterPos2i" );
	qglRasterPos2iv = dllRasterPos2iv = SDL_GL_GetProcAddress( "glRasterPos2iv" );
	qglRasterPos2s = dllRasterPos2s = SDL_GL_GetProcAddress( "glRasterPos2s" );
	qglRasterPos2sv = dllRasterPos2sv = SDL_GL_GetProcAddress( "glRasterPos2sv" );
	qglRasterPos3d = dllRasterPos3d = SDL_GL_GetProcAddress( "glRasterPos3d" );
	qglRasterPos3dv = dllRasterPos3dv = SDL_GL_GetProcAddress( "glRasterPos3dv" );
	qglRasterPos3f = dllRasterPos3f = SDL_GL_GetProcAddress( "glRasterPos3f" );
	qglRasterPos3fv = dllRasterPos3fv = SDL_GL_GetProcAddress( "glRasterPos3fv" );
	qglRasterPos3i = dllRasterPos3i = SDL_GL_GetProcAddress( "glRasterPos3i" );
	qglRasterPos3iv = dllRasterPos3iv = SDL_GL_GetProcAddress( "glRasterPos3iv" );
	qglRasterPos3s = dllRasterPos3s = SDL_GL_GetProcAddress( "glRasterPos3s" );
	qglRasterPos3sv = dllRasterPos3sv = SDL_GL_GetProcAddress( "glRasterPos3sv" );
	qglRasterPos4d = dllRasterPos4d = SDL_GL_GetProcAddress( "glRasterPos4d" );
	qglRasterPos4dv = dllRasterPos4dv = SDL_GL_GetProcAddress( "glRasterPos4dv" );
	qglRasterPos4f = dllRasterPos4f = SDL_GL_GetProcAddress( "glRasterPos4f" );
	qglRasterPos4fv = dllRasterPos4fv = SDL_GL_GetProcAddress( "glRasterPos4fv" );
	qglRasterPos4i = dllRasterPos4i = SDL_GL_GetProcAddress( "glRasterPos4i" );
	qglRasterPos4iv = dllRasterPos4iv = SDL_GL_GetProcAddress( "glRasterPos4iv" );
	qglRasterPos4s = dllRasterPos4s = SDL_GL_GetProcAddress( "glRasterPos4s" );
	qglRasterPos4sv = dllRasterPos4sv = SDL_GL_GetProcAddress( "glRasterPos4sv" );
	qglReadBuffer = dllReadBuffer = SDL_GL_GetProcAddress( "glReadBuffer" );
	qglReadPixels = dllReadPixels = SDL_GL_GetProcAddress( "glReadPixels" );
	qglRectd = dllRectd = SDL_GL_GetProcAddress( "glRectd" );
	qglRectdv = dllRectdv = SDL_GL_GetProcAddress( "glRectdv" );
	qglRectf = dllRectf = SDL_GL_GetProcAddress( "glRectf" );
	qglRectfv = dllRectfv = SDL_GL_GetProcAddress( "glRectfv" );
	qglRecti = dllRecti = SDL_GL_GetProcAddress( "glRecti" );
	qglRectiv = dllRectiv = SDL_GL_GetProcAddress( "glRectiv" );
	qglRects = dllRects = SDL_GL_GetProcAddress( "glRects" );
	qglRectsv = dllRectsv = SDL_GL_GetProcAddress( "glRectsv" );
	qglRenderMode = dllRenderMode = SDL_GL_GetProcAddress( "glRenderMode" );
	qglRotated = dllRotated = SDL_GL_GetProcAddress( "glRotated" );
	qglRotatef = dllRotatef = SDL_GL_GetProcAddress( "glRotatef" );
	qglScaled = dllScaled = SDL_GL_GetProcAddress( "glScaled" );
	qglScalef = dllScalef = SDL_GL_GetProcAddress( "glScalef" );
	qglScissor = dllScissor = SDL_GL_GetProcAddress( "glScissor" );
	qglSelectBuffer = dllSelectBuffer = SDL_GL_GetProcAddress( "glSelectBuffer" );
	qglShadeModel = dllShadeModel = SDL_GL_GetProcAddress( "glShadeModel" );
	qglStencilFunc = dllStencilFunc = SDL_GL_GetProcAddress( "glStencilFunc" );
	qglStencilMask = dllStencilMask = SDL_GL_GetProcAddress( "glStencilMask" );
	qglStencilOp = dllStencilOp = SDL_GL_GetProcAddress( "glStencilOp" );
	qglTexCoord1d = dllTexCoord1d = SDL_GL_GetProcAddress( "glTexCoord1d" );
	qglTexCoord1dv = dllTexCoord1dv = SDL_GL_GetProcAddress( "glTexCoord1dv" );
	qglTexCoord1f = dllTexCoord1f = SDL_GL_GetProcAddress( "glTexCoord1f" );
	qglTexCoord1fv = dllTexCoord1fv = SDL_GL_GetProcAddress( "glTexCoord1fv" );
	qglTexCoord1i = dllTexCoord1i = SDL_GL_GetProcAddress( "glTexCoord1i" );
	qglTexCoord1iv = dllTexCoord1iv = SDL_GL_GetProcAddress( "glTexCoord1iv" );
	qglTexCoord1s = dllTexCoord1s = SDL_GL_GetProcAddress( "glTexCoord1s" );
	qglTexCoord1sv = dllTexCoord1sv = SDL_GL_GetProcAddress( "glTexCoord1sv" );
	qglTexCoord2d = dllTexCoord2d = SDL_GL_GetProcAddress( "glTexCoord2d" );
	qglTexCoord2dv = dllTexCoord2dv = SDL_GL_GetProcAddress( "glTexCoord2dv" );
	qglTexCoord2f = dllTexCoord2f = SDL_GL_GetProcAddress( "glTexCoord2f" );
	qglTexCoord2fv = dllTexCoord2fv = SDL_GL_GetProcAddress( "glTexCoord2fv" );
	qglTexCoord2i = dllTexCoord2i = SDL_GL_GetProcAddress( "glTexCoord2i" );
	qglTexCoord2iv = dllTexCoord2iv = SDL_GL_GetProcAddress( "glTexCoord2iv" );
	qglTexCoord2s = dllTexCoord2s = SDL_GL_GetProcAddress( "glTexCoord2s" );
	qglTexCoord2sv = dllTexCoord2sv = SDL_GL_GetProcAddress( "glTexCoord2sv" );
	qglTexCoord3d = dllTexCoord3d = SDL_GL_GetProcAddress( "glTexCoord3d" );
	qglTexCoord3dv = dllTexCoord3dv = SDL_GL_GetProcAddress( "glTexCoord3dv" );
	qglTexCoord3f = dllTexCoord3f = SDL_GL_GetProcAddress( "glTexCoord3f" );
	qglTexCoord3fv = dllTexCoord3fv = SDL_GL_GetProcAddress( "glTexCoord3fv" );
	qglTexCoord3i = dllTexCoord3i = SDL_GL_GetProcAddress( "glTexCoord3i" );
	qglTexCoord3iv = dllTexCoord3iv = SDL_GL_GetProcAddress( "glTexCoord3iv" );
	qglTexCoord3s = dllTexCoord3s = SDL_GL_GetProcAddress( "glTexCoord3s" );
	qglTexCoord3sv = dllTexCoord3sv = SDL_GL_GetProcAddress( "glTexCoord3sv" );
	qglTexCoord4d = dllTexCoord4d = SDL_GL_GetProcAddress( "glTexCoord4d" );
	qglTexCoord4dv = dllTexCoord4dv = SDL_GL_GetProcAddress( "glTexCoord4dv" );
	qglTexCoord4f = dllTexCoord4f = SDL_GL_GetProcAddress( "glTexCoord4f" );
	qglTexCoord4fv = dllTexCoord4fv = SDL_GL_GetProcAddress( "glTexCoord4fv" );
	qglTexCoord4i = dllTexCoord4i = SDL_GL_GetProcAddress( "glTexCoord4i" );
	qglTexCoord4iv = dllTexCoord4iv = SDL_GL_GetProcAddress( "glTexCoord4iv" );
	qglTexCoord4s = dllTexCoord4s = SDL_GL_GetProcAddress( "glTexCoord4s" );
	qglTexCoord4sv = dllTexCoord4sv = SDL_GL_GetProcAddress( "glTexCoord4sv" );
	qglTexCoordPointer = dllTexCoordPointer = SDL_GL_GetProcAddress( "glTexCoordPointer" );
	qglTexEnvf = dllTexEnvf = SDL_GL_GetProcAddress( "glTexEnvf" );
	qglTexEnvfv = dllTexEnvfv = SDL_GL_GetProcAddress( "glTexEnvfv" );
	qglTexEnvi = dllTexEnvi = SDL_GL_GetProcAddress( "glTexEnvi" );
	qglTexEnviv = dllTexEnviv = SDL_GL_GetProcAddress( "glTexEnviv" );
	qglTexGend = dllTexGend = SDL_GL_GetProcAddress( "glTexGend" );
	qglTexGendv = dllTexGendv = SDL_GL_GetProcAddress( "glTexGendv" );
	qglTexGenf = dllTexGenf = SDL_GL_GetProcAddress( "glTexGenf" );
	qglTexGenfv = dllTexGenfv = SDL_GL_GetProcAddress( "glTexGenfv" );
	qglTexGeni = dllTexGeni = SDL_GL_GetProcAddress( "glTexGeni" );
	qglTexGeniv = dllTexGeniv = SDL_GL_GetProcAddress( "glTexGeniv" );
	qglTexImage1D = dllTexImage1D = SDL_GL_GetProcAddress( "glTexImage1D" );
	qglTexImage2D = dllTexImage2D = SDL_GL_GetProcAddress( "glTexImage2D" );
	qglTexParameterf = dllTexParameterf = SDL_GL_GetProcAddress( "glTexParameterf" );
	qglTexParameterfv = dllTexParameterfv = SDL_GL_GetProcAddress( "glTexParameterfv" );
	qglTexParameteri = dllTexParameteri = SDL_GL_GetProcAddress( "glTexParameteri" );
	qglTexParameteriv = dllTexParameteriv = SDL_GL_GetProcAddress( "glTexParameteriv" );
	qglTexSubImage1D = dllTexSubImage1D = SDL_GL_GetProcAddress( "glTexSubImage1D" );
	qglTexSubImage2D = dllTexSubImage2D = SDL_GL_GetProcAddress( "glTexSubImage2D" );
	qglTranslated = dllTranslated = SDL_GL_GetProcAddress( "glTranslated" );
	qglTranslatef = dllTranslatef = SDL_GL_GetProcAddress( "glTranslatef" );
	qglVertex2d = dllVertex2d = SDL_GL_GetProcAddress( "glVertex2d" );
	qglVertex2dv = dllVertex2dv = SDL_GL_GetProcAddress( "glVertex2dv" );
	qglVertex2f = dllVertex2f = SDL_GL_GetProcAddress( "glVertex2f" );
	qglVertex2fv = dllVertex2fv = SDL_GL_GetProcAddress( "glVertex2fv" );
	qglVertex2i = dllVertex2i = SDL_GL_GetProcAddress( "glVertex2i" );
	qglVertex2iv = dllVertex2iv = SDL_GL_GetProcAddress( "glVertex2iv" );
	qglVertex2s = dllVertex2s = SDL_GL_GetProcAddress( "glVertex2s" );
	qglVertex2sv = dllVertex2sv = SDL_GL_GetProcAddress( "glVertex2sv" );
	qglVertex3d = dllVertex3d = SDL_GL_GetProcAddress( "glVertex3d" );
	qglVertex3dv = dllVertex3dv = SDL_GL_GetProcAddress( "glVertex3dv" );
	qglVertex3f = dllVertex3f = SDL_GL_GetProcAddress( "glVertex3f" );
	qglVertex3fv = dllVertex3fv = SDL_GL_GetProcAddress( "glVertex3fv" );
	qglVertex3i = dllVertex3i = SDL_GL_GetProcAddress( "glVertex3i" );
	qglVertex3iv = dllVertex3iv = SDL_GL_GetProcAddress( "glVertex3iv" );
	qglVertex3s = dllVertex3s = SDL_GL_GetProcAddress( "glVertex3s" );
	qglVertex3sv = dllVertex3sv = SDL_GL_GetProcAddress( "glVertex3sv" );
	qglVertex4d = dllVertex4d = SDL_GL_GetProcAddress( "glVertex4d" );
	qglVertex4dv = dllVertex4dv = SDL_GL_GetProcAddress( "glVertex4dv" );
	qglVertex4f = dllVertex4f = SDL_GL_GetProcAddress( "glVertex4f" );
	qglVertex4fv = dllVertex4fv = SDL_GL_GetProcAddress( "glVertex4fv" );
	qglVertex4i = dllVertex4i = SDL_GL_GetProcAddress( "glVertex4i" );
	qglVertex4iv = dllVertex4iv = SDL_GL_GetProcAddress( "glVertex4iv" );
	qglVertex4s = dllVertex4s = SDL_GL_GetProcAddress( "glVertex4s" );
	qglVertex4sv = dllVertex4sv = SDL_GL_GetProcAddress( "glVertex4sv" );
	qglVertexPointer = dllVertexPointer = SDL_GL_GetProcAddress( "glVertexPointer" );
	qglViewport = dllViewport = SDL_GL_GetProcAddress( "glViewport" );
	qglCreateShader = dllCreateShader = SDL_GL_GetProcAddress( "glCreateShader" );
	qglDeleteShader = dllDeleteShader = SDL_GL_GetProcAddress( "glDeleteShader" );
	qglShaderSource = dllShaderSource = SDL_GL_GetProcAddress( "glShaderSource" );
	qglGetProgramiv = dllGetProgramiv = SDL_GL_GetProcAddress( "glGetProgramiv" );
	qglGetProgramInfoLog = dllGetProgramInfoLog = SDL_GL_GetProcAddress( "glGetProgramInfoLog" );
	qglAttachShader = dllAttachShader = SDL_GL_GetProcAddress( "glAttachShader" );
	qglLinkProgram = dllLinkProgram = SDL_GL_GetProcAddress( "glLinkProgram" );
	qglCreateProgram = dllCreateProgram = SDL_GL_GetProcAddress( "glCreateProgram" );
	qglDeleteProgram = dllDeleteProgram = SDL_GL_GetProcAddress( "glDeleteProgram" );
	qglUseProgram = dllUseProgram = SDL_GL_GetProcAddress( "glUseProgram" );
	qglCompileShader = dllCompileShader = SDL_GL_GetProcAddress( "glCompileShader" );
	qglGetShaderiv = dllGetShaderiv = SDL_GL_GetProcAddress( "glGetShaderiv" );
	qglGetShaderInfoLog = dllGetShaderInfoLog = SDL_GL_GetProcAddress( "glGetShaderInfoLog" );
	// The two pointer declarations have different return types in the debug records.
	dllGetUniformLocation = SDL_GL_GetProcAddress( "glGetUniformLocation" );
	qglGetUniformLocation = (GLint (*)( GLuint, const GLchar * ))dllGetUniformLocation;
	qglUniform1ui = dllUniform1ui = SDL_GL_GetProcAddress( "glUniform1ui" );
	qglIsRenderbufferEXT = SDL_GL_GetProcAddress( "glIsRenderbufferEXT" );
	qglBindRenderbufferEXT = SDL_GL_GetProcAddress( "glBindRenderbufferEXT" );
	qglDeleteRenderbuffersEXT = SDL_GL_GetProcAddress( "glDeleteRenderbuffersEXT" );
	qglGenRenderbuffersEXT = SDL_GL_GetProcAddress( "glGenRenderbuffersEXT" );
	qglRenderbufferStorageEXT = SDL_GL_GetProcAddress( "glRenderbufferStorageEXT" );
	qglGetRenderbufferParameterivEXT = SDL_GL_GetProcAddress( "glGetRenderbufferParameterivEXT" );
	qglBindFramebufferEXT = SDL_GL_GetProcAddress( "glBindFramebufferEXT" );
	qglDeleteFramebuffersEXT = SDL_GL_GetProcAddress( "glDeleteFramebuffersEXT" );
	qglGenFramebuffersEXT = SDL_GL_GetProcAddress( "glGenFramebuffersEXT" );
	qglCheckFramebufferStatusEXT = SDL_GL_GetProcAddress( "glCheckFramebufferStatusEXT" );
	qglFramebufferTexture2DEXT = SDL_GL_GetProcAddress( "glFramebufferTexture2DEXT" );
	qglFramebufferRenderbufferEXT = SDL_GL_GetProcAddress( "glFramebufferRenderbufferEXT" );
	qglBlitFramebufferEXT = SDL_GL_GetProcAddress( "glBlitFramebufferEXT" );
	qglRenderbufferStorageMultisampleEXT = SDL_GL_GetProcAddress( "glRenderbufferStorageMultisampleEXT" );
	qglPointParameterfEXT = NULL;
	qglPointParameterfvEXT = NULL;
	qglColorTableEXT = NULL;
	qglSelectTextureSGIS = NULL;
	qglMTexCoord2fSGIS = NULL;
	qwglSwapBuffers = NULL;

	return glw_state.hinstOpenGL;
}

void GLimp_EnableLogging( void )
{
	int enable = glw_state.log_fp == NULL;
	if ( !enable )
	{
		FS_Close( glw_state.log_fp );
		glw_state.log_fp = NULL;

		qglAccum = dllAccum;
		qglAlphaFunc = dllAlphaFunc;
		qglAreTexturesResident = dllAreTexturesResident;
		qglArrayElement = dllArrayElement;
		qglBegin = dllBegin;
		qglBindTexture = dllBindTexture;
		qglBitmap = dllBitmap;
		qglBlendFunc = dllBlendFunc;
		qglCallList = dllCallList;
		qglCallLists = dllCallLists;
		qglClear = dllClear;
		qglClearAccum = dllClearAccum;
		qglClearColor = dllClearColor;
		qglClearDepth = dllClearDepth;
		qglClearIndex = dllClearIndex;
		qglClearStencil = dllClearStencil;
		qglClipPlane = dllClipPlane;
		qglColor3b = dllColor3b;
		qglColor3bv = dllColor3bv;
		qglColor3d = dllColor3d;
		qglColor3dv = dllColor3dv;
		qglColor3f = dllColor3f;
		qglColor3fv = dllColor3fv;
		qglColor3i = dllColor3i;
		qglColor3iv = dllColor3iv;
		qglColor3s = dllColor3s;
		qglColor3sv = dllColor3sv;
		qglColor3ub = dllColor3ub;
		qglColor3ubv = dllColor3ubv;
		qglColor3ui = dllColor3ui;
		qglColor3uiv = dllColor3uiv;
		qglColor3us = dllColor3us;
		qglColor3usv = dllColor3usv;
		qglColor4b = dllColor4b;
		qglColor4bv = dllColor4bv;
		qglColor4d = dllColor4d;
		qglColor4dv = dllColor4dv;
		qglColor4f = dllColor4f;
		qglColor4fv = dllColor4fv;
		qglColor4i = dllColor4i;
		qglColor4iv = dllColor4iv;
		qglColor4s = dllColor4s;
		qglColor4sv = dllColor4sv;
		qglColor4ub = dllColor4ub;
		qglColor4ubv = dllColor4ubv;
		qglColor4ui = dllColor4ui;
		qglColor4uiv = dllColor4uiv;
		qglColor4us = dllColor4us;
		qglColor4usv = dllColor4usv;
		qglColorMask = dllColorMask;
		qglColorMaterial = dllColorMaterial;
		qglColorPointer = dllColorPointer;
		qglCopyPixels = dllCopyPixels;
		qglCopyTexImage1D = dllCopyTexImage1D;
		qglCopyTexImage2D = dllCopyTexImage2D;
		qglCopyTexSubImage1D = dllCopyTexSubImage1D;
		qglCopyTexSubImage2D = dllCopyTexSubImage2D;
		qglCullFace = dllCullFace;
		qglDeleteLists = dllDeleteLists;
		qglDeleteTextures = dllDeleteTextures;
		qglDepthFunc = dllDepthFunc;
		qglDepthMask = dllDepthMask;
		qglDepthRange = dllDepthRange;
		qglDisable = dllDisable;
		qglDisableClientState = dllDisableClientState;
		qglDrawArrays = dllDrawArrays;
		qglDrawBuffer = dllDrawBuffer;
		qglDrawElements = dllDrawElements;
		qglDrawPixels = dllDrawPixels;
		qglEdgeFlag = dllEdgeFlag;
		qglEdgeFlagPointer = dllEdgeFlagPointer;
		qglEdgeFlagv = dllEdgeFlagv;
		qglEnable = dllEnable;
		qglEnableClientState = dllEnableClientState;
		qglEnd = dllEnd;
		qglEndList = dllEndList;
		qglEvalCoord1d = dllEvalCoord1d;
		qglEvalCoord1dv = dllEvalCoord1dv;
		qglEvalCoord1f = dllEvalCoord1f;
		qglEvalCoord1fv = dllEvalCoord1fv;
		qglEvalCoord2d = dllEvalCoord2d;
		qglEvalCoord2dv = dllEvalCoord2dv;
		qglEvalCoord2f = dllEvalCoord2f;
		qglEvalCoord2fv = dllEvalCoord2fv;
		qglEvalMesh1 = dllEvalMesh1;
		qglEvalMesh2 = dllEvalMesh2;
		qglEvalPoint1 = dllEvalPoint1;
		qglEvalPoint2 = dllEvalPoint2;
		qglFeedbackBuffer = dllFeedbackBuffer;
		qglFinish = dllFinish;
		qglFlush = dllFlush;
		qglFogf = dllFogf;
		qglFogfv = dllFogfv;
		qglFogi = dllFogi;
		qglFogiv = dllFogiv;
		qglFrontFace = dllFrontFace;
		qglFrustum = dllFrustum;
		qglGenLists = dllGenLists;
		qglGenTextures = dllGenTextures;
		qglGetBooleanv = dllGetBooleanv;
		qglGetClipPlane = dllGetClipPlane;
		qglGetDoublev = dllGetDoublev;
		qglGetError = dllGetError;
		qglGetFloatv = dllGetFloatv;
		qglGetIntegerv = dllGetIntegerv;
		qglGetLightfv = dllGetLightfv;
		qglGetLightiv = dllGetLightiv;
		qglGetMapdv = dllGetMapdv;
		qglGetMapfv = dllGetMapfv;
		qglGetMapiv = dllGetMapiv;
		qglGetMaterialfv = dllGetMaterialfv;
		qglGetMaterialiv = dllGetMaterialiv;
		qglGetPixelMapfv = dllGetPixelMapfv;
		qglGetPixelMapuiv = dllGetPixelMapuiv;
		qglGetPixelMapusv = dllGetPixelMapusv;
		qglGetPointerv = dllGetPointerv;
		qglGetPolygonStipple = dllGetPolygonStipple;
		qglGetString = dllGetString;
		qglGetTexEnvfv = dllGetTexEnvfv;
		qglGetTexEnviv = dllGetTexEnviv;
		qglGetTexGendv = dllGetTexGendv;
		qglGetTexGenfv = dllGetTexGenfv;
		qglGetTexGeniv = dllGetTexGeniv;
		qglGetTexImage = dllGetTexImage;
		qglGetTexLevelParameterfv = dllGetTexLevelParameterfv;
		qglGetTexLevelParameteriv = dllGetTexLevelParameteriv;
		qglGetTexParameterfv = dllGetTexParameterfv;
		qglGetTexParameteriv = dllGetTexParameteriv;
		qglHint = dllHint;
		qglIndexMask = dllIndexMask;
		qglIndexPointer = dllIndexPointer;
		qglIndexd = dllIndexd;
		qglIndexdv = dllIndexdv;
		qglIndexf = dllIndexf;
		qglIndexfv = dllIndexfv;
		qglIndexi = dllIndexi;
		qglIndexiv = dllIndexiv;
		qglIndexs = dllIndexs;
		qglIndexsv = dllIndexsv;
		qglIndexub = dllIndexub;
		qglIndexubv = dllIndexubv;
		qglInitNames = dllInitNames;
		qglInterleavedArrays = dllInterleavedArrays;
		qglIsEnabled = dllIsEnabled;
		qglIsList = dllIsList;
		qglIsTexture = dllIsTexture;
		qglLightModelf = dllLightModelf;
		qglLightModelfv = dllLightModelfv;
		qglLightModeli = dllLightModeli;
		qglLightModeliv = dllLightModeliv;
		qglLightf = dllLightf;
		qglLightfv = dllLightfv;
		qglLighti = dllLighti;
		qglLightiv = dllLightiv;
		qglLineStipple = dllLineStipple;
		qglLineWidth = dllLineWidth;
		qglListBase = dllListBase;
		qglLoadIdentity = dllLoadIdentity;
		qglLoadMatrixd = dllLoadMatrixd;
		qglLoadMatrixf = dllLoadMatrixf;
		qglLoadName = dllLoadName;
		qglLogicOp = dllLogicOp;
		qglMap1d = dllMap1d;
		qglMap1f = dllMap1f;
		qglMap2d = dllMap2d;
		qglMap2f = dllMap2f;
		qglMapGrid1d = dllMapGrid1d;
		qglMapGrid1f = dllMapGrid1f;
		qglMapGrid2d = dllMapGrid2d;
		qglMapGrid2f = dllMapGrid2f;
		qglMaterialf = dllMaterialf;
		qglMaterialfv = dllMaterialfv;
		qglMateriali = dllMateriali;
		qglMaterialiv = dllMaterialiv;
		qglMatrixMode = dllMatrixMode;
		qglMultMatrixd = dllMultMatrixd;
		qglMultMatrixf = dllMultMatrixf;
		qglNewList = dllNewList;
		qglNormal3b = dllNormal3b;
		qglNormal3bv = dllNormal3bv;
		qglNormal3d = dllNormal3d;
		qglNormal3dv = dllNormal3dv;
		qglNormal3f = dllNormal3f;
		qglNormal3fv = dllNormal3fv;
		qglNormal3i = dllNormal3i;
		qglNormal3iv = dllNormal3iv;
		qglNormal3s = dllNormal3s;
		qglNormal3sv = dllNormal3sv;
		qglNormalPointer = dllNormalPointer;
		qglOrtho = dllOrtho;
		qglPassThrough = dllPassThrough;
		qglPixelMapfv = dllPixelMapfv;
		qglPixelMapuiv = dllPixelMapuiv;
		qglPixelMapusv = dllPixelMapusv;
		qglPixelStoref = dllPixelStoref;
		qglPixelStorei = dllPixelStorei;
		qglPixelTransferf = dllPixelTransferf;
		qglPixelTransferi = dllPixelTransferi;
		qglPixelZoom = dllPixelZoom;
		qglPointSize = dllPointSize;
		qglPolygonMode = dllPolygonMode;
		qglPolygonOffset = dllPolygonOffset;
		qglPolygonStipple = dllPolygonStipple;
		qglPopAttrib = dllPopAttrib;
		qglPopClientAttrib = dllPopClientAttrib;
		qglPopMatrix = dllPopMatrix;
		qglPopName = dllPopName;
		qglPrioritizeTextures = dllPrioritizeTextures;
		qglPushAttrib = dllPushAttrib;
		qglPushClientAttrib = dllPushClientAttrib;
		qglPushMatrix = dllPushMatrix;
		qglPushName = dllPushName;
		qglRasterPos2d = dllRasterPos2d;
		qglRasterPos2dv = dllRasterPos2dv;
		qglRasterPos2f = dllRasterPos2f;
		qglRasterPos2fv = dllRasterPos2fv;
		qglRasterPos2i = dllRasterPos2i;
		qglRasterPos2iv = dllRasterPos2iv;
		qglRasterPos2s = dllRasterPos2s;
		qglRasterPos2sv = dllRasterPos2sv;
		qglRasterPos3d = dllRasterPos3d;
		qglRasterPos3dv = dllRasterPos3dv;
		qglRasterPos3f = dllRasterPos3f;
		qglRasterPos3fv = dllRasterPos3fv;
		qglRasterPos3i = dllRasterPos3i;
		qglRasterPos3iv = dllRasterPos3iv;
		qglRasterPos3s = dllRasterPos3s;
		qglRasterPos3sv = dllRasterPos3sv;
		qglRasterPos4d = dllRasterPos4d;
		qglRasterPos4dv = dllRasterPos4dv;
		qglRasterPos4f = dllRasterPos4f;
		qglRasterPos4fv = dllRasterPos4fv;
		qglRasterPos4i = dllRasterPos4i;
		qglRasterPos4iv = dllRasterPos4iv;
		qglRasterPos4s = dllRasterPos4s;
		qglRasterPos4sv = dllRasterPos4sv;
		qglReadBuffer = dllReadBuffer;
		qglReadPixels = dllReadPixels;
		qglRectd = dllRectd;
		qglRectdv = dllRectdv;
		qglRectf = dllRectf;
		qglRectfv = dllRectfv;
		qglRecti = dllRecti;
		qglRectiv = dllRectiv;
		qglRects = dllRects;
		qglRectsv = dllRectsv;
		qglRenderMode = dllRenderMode;
		qglRotated = dllRotated;
		qglRotatef = dllRotatef;
		qglScaled = dllScaled;
		qglScalef = dllScalef;
		qglScissor = dllScissor;
		qglSelectBuffer = dllSelectBuffer;
		qglShadeModel = dllShadeModel;
		qglStencilFunc = dllStencilFunc;
		qglStencilMask = dllStencilMask;
		qglStencilOp = dllStencilOp;
		qglTexCoord1d = dllTexCoord1d;
		qglTexCoord1dv = dllTexCoord1dv;
		qglTexCoord1f = dllTexCoord1f;
		qglTexCoord1fv = dllTexCoord1fv;
		qglTexCoord1i = dllTexCoord1i;
		qglTexCoord1iv = dllTexCoord1iv;
		qglTexCoord1s = dllTexCoord1s;
		qglTexCoord1sv = dllTexCoord1sv;
		qglTexCoord2d = dllTexCoord2d;
		qglTexCoord2dv = dllTexCoord2dv;
		qglTexCoord2f = dllTexCoord2f;
		qglTexCoord2fv = dllTexCoord2fv;
		qglTexCoord2i = dllTexCoord2i;
		qglTexCoord2iv = dllTexCoord2iv;
		qglTexCoord2s = dllTexCoord2s;
		qglTexCoord2sv = dllTexCoord2sv;
		qglTexCoord3d = dllTexCoord3d;
		qglTexCoord3dv = dllTexCoord3dv;
		qglTexCoord3f = dllTexCoord3f;
		qglTexCoord3fv = dllTexCoord3fv;
		qglTexCoord3i = dllTexCoord3i;
		qglTexCoord3iv = dllTexCoord3iv;
		qglTexCoord3s = dllTexCoord3s;
		qglTexCoord3sv = dllTexCoord3sv;
		qglTexCoord4d = dllTexCoord4d;
		qglTexCoord4dv = dllTexCoord4dv;
		qglTexCoord4f = dllTexCoord4f;
		qglTexCoord4fv = dllTexCoord4fv;
		qglTexCoord4i = dllTexCoord4i;
		qglTexCoord4iv = dllTexCoord4iv;
		qglTexCoord4s = dllTexCoord4s;
		qglTexCoord4sv = dllTexCoord4sv;
		qglTexCoordPointer = dllTexCoordPointer;
		qglTexEnvf = dllTexEnvf;
		qglTexEnvfv = dllTexEnvfv;
		qglTexEnvi = dllTexEnvi;
		qglTexEnviv = dllTexEnviv;
		qglTexGend = dllTexGend;
		qglTexGendv = dllTexGendv;
		qglTexGenf = dllTexGenf;
		qglTexGenfv = dllTexGenfv;
		qglTexGeni = dllTexGeni;
		qglTexGeniv = dllTexGeniv;
		qglTexImage1D = dllTexImage1D;
		qglTexImage2D = dllTexImage2D;
		qglTexParameterf = dllTexParameterf;
		qglTexParameterfv = dllTexParameterfv;
		qglTexParameteri = dllTexParameteri;
		qglTexParameteriv = dllTexParameteriv;
		qglTexSubImage1D = dllTexSubImage1D;
		qglTexSubImage2D = dllTexSubImage2D;
		qglTranslated = dllTranslated;
		qglTranslatef = dllTranslatef;
		qglVertex2d = dllVertex2d;
		qglVertex2dv = dllVertex2dv;
		qglVertex2f = dllVertex2f;
		qglVertex2fv = dllVertex2fv;
		qglVertex2i = dllVertex2i;
		qglVertex2iv = dllVertex2iv;
		qglVertex2s = dllVertex2s;
		qglVertex2sv = dllVertex2sv;
		qglVertex3d = dllVertex3d;
		qglVertex3dv = dllVertex3dv;
		qglVertex3f = dllVertex3f;
		qglVertex3fv = dllVertex3fv;
		qglVertex3i = dllVertex3i;
		qglVertex3iv = dllVertex3iv;
		qglVertex3s = dllVertex3s;
		qglVertex3sv = dllVertex3sv;
		qglVertex4d = dllVertex4d;
		qglVertex4dv = dllVertex4dv;
		qglVertex4f = dllVertex4f;
		qglVertex4fv = dllVertex4fv;
		qglVertex4i = dllVertex4i;
		qglVertex4iv = dllVertex4iv;
		qglVertex4s = dllVertex4s;
		qglVertex4sv = dllVertex4sv;
		qglVertexPointer = dllVertexPointer;
		qglViewport = dllViewport;
	}
	else
	{
		struct tm *newtime;
		time_t aclock;
		char buffer[1024];

		time( &aclock );
		newtime = localtime( &aclock );
		asctime( newtime );
		snprintf( buffer, sizeof( buffer ), "\\gl.log" );
		glw_state.log_fp = FS_Open( buffer, "wt" );
		FS_FPrintf( glw_state.log_fp, "%s\n", asctime( newtime ) );

		qglAccum = logAccum;
		qglAlphaFunc = logAlphaFunc;
		qglAreTexturesResident = logAreTexturesResident;
		qglArrayElement = logArrayElement;
		qglBegin = logBegin;
		qglBindTexture = logBindTexture;
		qglBitmap = logBitmap;
		qglBlendFunc = logBlendFunc;
		qglCallList = logCallList;
		qglCallLists = logCallLists;
		qglClear = logClear;
		qglClearAccum = logClearAccum;
		qglClearColor = logClearColor;
		qglClearDepth = logClearDepth;
		qglClearIndex = logClearIndex;
		qglClearStencil = logClearStencil;
		qglClipPlane = logClipPlane;
		qglColor3b = logColor3b;
		qglColor3bv = logColor3bv;
		qglColor3d = logColor3d;
		qglColor3dv = logColor3dv;
		qglColor3f = logColor3f;
		qglColor3fv = logColor3fv;
		qglColor3i = logColor3i;
		qglColor3iv = logColor3iv;
		qglColor3s = logColor3s;
		qglColor3sv = logColor3sv;
		qglColor3ub = logColor3ub;
		qglColor3ubv = logColor3ubv;
		qglColor3ui = logColor3ui;
		qglColor3uiv = logColor3uiv;
		qglColor3us = logColor3us;
		qglColor3usv = logColor3usv;
		qglColor4b = logColor4b;
		qglColor4bv = logColor4bv;
		qglColor4d = logColor4d;
		qglColor4dv = logColor4dv;
		qglColor4f = logColor4f;
		qglColor4fv = logColor4fv;
		qglColor4i = logColor4i;
		qglColor4iv = logColor4iv;
		qglColor4s = logColor4s;
		qglColor4sv = logColor4sv;
		qglColor4ub = logColor4ub;
		qglColor4ubv = logColor4ubv;
		qglColor4ui = logColor4ui;
		qglColor4uiv = logColor4uiv;
		qglColor4us = logColor4us;
		qglColor4usv = logColor4usv;
		qglColorMask = logColorMask;
		qglColorMaterial = logColorMaterial;
		qglColorPointer = logColorPointer;
		qglCopyPixels = logCopyPixels;
		qglCopyTexImage1D = logCopyTexImage1D;
		qglCopyTexImage2D = logCopyTexImage2D;
		qglCopyTexSubImage1D = logCopyTexSubImage1D;
		qglCopyTexSubImage2D = logCopyTexSubImage2D;
		qglCullFace = logCullFace;
		qglDeleteLists = logDeleteLists;
		qglDeleteTextures = logDeleteTextures;
		qglDepthFunc = logDepthFunc;
		qglDepthMask = logDepthMask;
		qglDepthRange = logDepthRange;
		qglDisable = logDisable;
		qglDisableClientState = logDisableClientState;
		qglDrawArrays = logDrawArrays;
		qglDrawBuffer = logDrawBuffer;
		qglDrawElements = logDrawElements;
		qglDrawPixels = logDrawPixels;
		qglEdgeFlag = logEdgeFlag;
		qglEdgeFlagPointer = logEdgeFlagPointer;
		qglEdgeFlagv = logEdgeFlagv;
		qglEnable = logEnable;
		qglEnableClientState = logEnableClientState;
		qglEnd = logEnd;
		qglEndList = logEndList;
		qglEvalCoord1d = logEvalCoord1d;
		qglEvalCoord1dv = logEvalCoord1dv;
		qglEvalCoord1f = logEvalCoord1f;
		qglEvalCoord1fv = logEvalCoord1fv;
		qglEvalCoord2d = logEvalCoord2d;
		qglEvalCoord2dv = logEvalCoord2dv;
		qglEvalCoord2f = logEvalCoord2f;
		qglEvalCoord2fv = logEvalCoord2fv;
		qglEvalMesh1 = logEvalMesh1;
		qglEvalMesh2 = logEvalMesh2;
		qglEvalPoint1 = logEvalPoint1;
		qglEvalPoint2 = logEvalPoint2;
		qglFeedbackBuffer = logFeedbackBuffer;
		qglFinish = logFinish;
		qglFlush = logFlush;
		qglFogf = logFogf;
		qglFogfv = logFogfv;
		qglFogi = logFogi;
		qglFogiv = logFogiv;
		qglFrontFace = logFrontFace;
		qglFrustum = logFrustum;
		qglGenLists = logGenLists;
		qglGenTextures = logGenTextures;
		qglGetBooleanv = logGetBooleanv;
		qglGetClipPlane = logGetClipPlane;
		qglGetDoublev = logGetDoublev;
		qglGetError = logGetError;
		qglGetFloatv = logGetFloatv;
		qglGetIntegerv = logGetIntegerv;
		qglGetLightfv = logGetLightfv;
		qglGetLightiv = logGetLightiv;
		qglGetMapdv = logGetMapdv;
		qglGetMapfv = logGetMapfv;
		qglGetMapiv = logGetMapiv;
		qglGetMaterialfv = logGetMaterialfv;
		qglGetMaterialiv = logGetMaterialiv;
		qglGetPixelMapfv = logGetPixelMapfv;
		qglGetPixelMapuiv = logGetPixelMapuiv;
		qglGetPixelMapusv = logGetPixelMapusv;
		qglGetPointerv = logGetPointerv;
		qglGetPolygonStipple = logGetPolygonStipple;
		qglGetString = logGetString;
		qglGetTexEnvfv = logGetTexEnvfv;
		qglGetTexEnviv = logGetTexEnviv;
		qglGetTexGendv = logGetTexGendv;
		qglGetTexGenfv = logGetTexGenfv;
		qglGetTexGeniv = logGetTexGeniv;
		qglGetTexImage = logGetTexImage;
		qglGetTexLevelParameterfv = logGetTexLevelParameterfv;
		qglGetTexLevelParameteriv = logGetTexLevelParameteriv;
		qglGetTexParameterfv = logGetTexParameterfv;
		qglGetTexParameteriv = logGetTexParameteriv;
		qglHint = logHint;
		qglIndexMask = logIndexMask;
		qglIndexPointer = logIndexPointer;
		qglIndexd = logIndexd;
		qglIndexdv = logIndexdv;
		qglIndexf = logIndexf;
		qglIndexfv = logIndexfv;
		qglIndexi = logIndexi;
		qglIndexiv = logIndexiv;
		qglIndexs = logIndexs;
		qglIndexsv = logIndexsv;
		qglIndexub = logIndexub;
		qglIndexubv = logIndexubv;
		qglInitNames = logInitNames;
		qglInterleavedArrays = logInterleavedArrays;
		qglIsEnabled = logIsEnabled;
		qglIsList = logIsList;
		qglIsTexture = logIsTexture;
		qglLightModelf = logLightModelf;
		qglLightModelfv = logLightModelfv;
		qglLightModeli = logLightModeli;
		qglLightModeliv = logLightModeliv;
		qglLightf = logLightf;
		qglLightfv = logLightfv;
		qglLighti = logLighti;
		qglLightiv = logLightiv;
		qglLineStipple = logLineStipple;
		qglLineWidth = logLineWidth;
		qglListBase = logListBase;
		qglLoadIdentity = logLoadIdentity;
		qglLoadMatrixd = logLoadMatrixd;
		qglLoadMatrixf = logLoadMatrixf;
		qglLoadName = logLoadName;
		qglLogicOp = logLogicOp;
		qglMap1d = logMap1d;
		qglMap1f = logMap1f;
		qglMap2d = logMap2d;
		qglMap2f = logMap2f;
		qglMapGrid1d = logMapGrid1d;
		qglMapGrid1f = logMapGrid1f;
		qglMapGrid2d = logMapGrid2d;
		qglMapGrid2f = logMapGrid2f;
		qglMaterialf = logMaterialf;
		qglMaterialfv = logMaterialfv;
		qglMateriali = logMateriali;
		qglMaterialiv = logMaterialiv;
		qglMatrixMode = logMatrixMode;
		qglMultMatrixd = logMultMatrixd;
		qglMultMatrixf = logMultMatrixf;
		qglNewList = logNewList;
		qglNormal3b = logNormal3b;
		qglNormal3bv = logNormal3bv;
		qglNormal3d = logNormal3d;
		qglNormal3dv = logNormal3dv;
		qglNormal3f = logNormal3f;
		qglNormal3fv = logNormal3fv;
		qglNormal3i = logNormal3i;
		qglNormal3iv = logNormal3iv;
		qglNormal3s = logNormal3s;
		qglNormal3sv = logNormal3sv;
		qglNormalPointer = logNormalPointer;
		qglOrtho = logOrtho;
		qglPassThrough = logPassThrough;
		qglPixelMapfv = logPixelMapfv;
		qglPixelMapuiv = logPixelMapuiv;
		qglPixelMapusv = logPixelMapusv;
		qglPixelStoref = logPixelStoref;
		qglPixelStorei = logPixelStorei;
		qglPixelTransferf = logPixelTransferf;
		qglPixelTransferi = logPixelTransferi;
		qglPixelZoom = logPixelZoom;
		qglPointSize = logPointSize;
		qglPolygonMode = logPolygonMode;
		qglPolygonOffset = logPolygonOffset;
		qglPolygonStipple = logPolygonStipple;
		qglPopAttrib = logPopAttrib;
		qglPopClientAttrib = logPopClientAttrib;
		qglPopMatrix = logPopMatrix;
		qglPopName = logPopName;
		qglPrioritizeTextures = logPrioritizeTextures;
		qglPushAttrib = logPushAttrib;
		qglPushClientAttrib = logPushClientAttrib;
		qglPushMatrix = logPushMatrix;
		qglPushName = logPushName;
		qglRasterPos2d = logRasterPos2d;
		qglRasterPos2dv = logRasterPos2dv;
		qglRasterPos2f = logRasterPos2f;
		qglRasterPos2fv = logRasterPos2fv;
		qglRasterPos2i = logRasterPos2i;
		qglRasterPos2iv = logRasterPos2iv;
		qglRasterPos2s = logRasterPos2s;
		qglRasterPos2sv = logRasterPos2sv;
		qglRasterPos3d = logRasterPos3d;
		qglRasterPos3dv = logRasterPos3dv;
		qglRasterPos3f = logRasterPos3f;
		qglRasterPos3fv = logRasterPos3fv;
		qglRasterPos3i = logRasterPos3i;
		qglRasterPos3iv = logRasterPos3iv;
		qglRasterPos3s = logRasterPos3s;
		qglRasterPos3sv = logRasterPos3sv;
		qglRasterPos4d = logRasterPos4d;
		qglRasterPos4dv = logRasterPos4dv;
		qglRasterPos4f = logRasterPos4f;
		qglRasterPos4fv = logRasterPos4fv;
		qglRasterPos4i = logRasterPos4i;
		qglRasterPos4iv = logRasterPos4iv;
		qglRasterPos4s = logRasterPos4s;
		qglRasterPos4sv = logRasterPos4sv;
		qglReadBuffer = logReadBuffer;
		qglReadPixels = logReadPixels;
		qglRectd = logRectd;
		qglRectdv = logRectdv;
		qglRectf = logRectf;
		qglRectfv = logRectfv;
		qglRecti = logRecti;
		qglRectiv = logRectiv;
		qglRects = logRects;
		qglRectsv = logRectsv;
		qglRenderMode = logRenderMode;
		qglRotated = logRotated;
		qglRotatef = logRotatef;
		qglScaled = logScaled;
		qglScalef = logScalef;
		qglScissor = logScissor;
		qglSelectBuffer = logSelectBuffer;
		qglShadeModel = logShadeModel;
		qglStencilFunc = logStencilFunc;
		qglStencilMask = logStencilMask;
		qglStencilOp = logStencilOp;
		qglTexCoord1d = logTexCoord1d;
		qglTexCoord1dv = logTexCoord1dv;
		qglTexCoord1f = logTexCoord1f;
		qglTexCoord1fv = logTexCoord1fv;
		qglTexCoord1i = logTexCoord1i;
		qglTexCoord1iv = logTexCoord1iv;
		qglTexCoord1s = logTexCoord1s;
		qglTexCoord1sv = logTexCoord1sv;
		qglTexCoord2d = logTexCoord2d;
		qglTexCoord2dv = logTexCoord2dv;
		qglTexCoord2f = logTexCoord2f;
		qglTexCoord2fv = logTexCoord2fv;
		qglTexCoord2i = logTexCoord2i;
		qglTexCoord2iv = logTexCoord2iv;
		qglTexCoord2s = logTexCoord2s;
		qglTexCoord2sv = logTexCoord2sv;
		qglTexCoord3d = logTexCoord3d;
		qglTexCoord3dv = logTexCoord3dv;
		qglTexCoord3f = logTexCoord3f;
		qglTexCoord3fv = logTexCoord3fv;
		qglTexCoord3i = logTexCoord3i;
		qglTexCoord3iv = logTexCoord3iv;
		qglTexCoord3s = logTexCoord3s;
		qglTexCoord3sv = logTexCoord3sv;
		qglTexCoord4d = logTexCoord4d;
		qglTexCoord4dv = logTexCoord4dv;
		qglTexCoord4f = logTexCoord4f;
		qglTexCoord4fv = logTexCoord4fv;
		qglTexCoord4i = logTexCoord4i;
		qglTexCoord4iv = logTexCoord4iv;
		qglTexCoord4s = logTexCoord4s;
		qglTexCoord4sv = logTexCoord4sv;
		qglTexCoordPointer = logTexCoordPointer;
		qglTexEnvf = logTexEnvf;
		qglTexEnvfv = logTexEnvfv;
		qglTexEnvi = logTexEnvi;
		qglTexEnviv = logTexEnviv;
		qglTexGend = logTexGend;
		qglTexGendv = logTexGendv;
		qglTexGenf = logTexGenf;
		qglTexGenfv = logTexGenfv;
		qglTexGeni = logTexGeni;
		qglTexGeniv = logTexGeniv;
		qglTexImage1D = logTexImage1D;
		qglTexImage2D = logTexImage2D;
		qglTexParameterf = logTexParameterf;
		qglTexParameterfv = logTexParameterfv;
		qglTexParameteri = logTexParameteri;
		qglTexParameteriv = logTexParameteriv;
		qglTexSubImage1D = logTexSubImage1D;
		qglTexSubImage2D = logTexSubImage2D;
		qglTranslated = logTranslated;
		qglTranslatef = logTranslatef;
		qglVertex2d = logVertex2d;
		qglVertex2dv = logVertex2dv;
		qglVertex2f = logVertex2f;
		qglVertex2fv = logVertex2fv;
		qglVertex2i = logVertex2i;
		qglVertex2iv = logVertex2iv;
		qglVertex2s = logVertex2s;
		qglVertex2sv = logVertex2sv;
		qglVertex3d = logVertex3d;
		qglVertex3dv = logVertex3dv;
		qglVertex3f = logVertex3f;
		qglVertex3fv = logVertex3fv;
		qglVertex3i = logVertex3i;
		qglVertex3iv = logVertex3iv;
		qglVertex3s = logVertex3s;
		qglVertex3sv = logVertex3sv;
		qglVertex4d = logVertex4d;
		qglVertex4dv = logVertex4dv;
		qglVertex4f = logVertex4f;
		qglVertex4fv = logVertex4fv;
		qglVertex4i = logVertex4i;
		qglVertex4iv = logVertex4iv;
		qglVertex4s = logVertex4s;
		qglVertex4sv = logVertex4sv;
		qglVertexPointer = logVertexPointer;
		qglViewport = logViewport;
	}
}

void GLimp_LogNewFrame( void )
{
	if ( glw_state.log_fp )
		FS_FPrintf( glw_state.log_fp, "*** R_BeginFrame ***\n" );
}
