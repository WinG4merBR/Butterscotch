#line 1 "E:\\Butterscotch\\build-tools-win10mobile\\gltest.c"
#line 1 "E:\\Butterscotch\\build-tools-win10mobile\\angle\\root\\Include\\GLES3/gl3.h"






































#line 1 "E:\\Butterscotch\\build-tools-win10mobile\\angle\\root\\Include\\GLES3/gl3platform.h"



















#line 1 "E:\\Butterscotch\\build-tools-win10mobile\\angle\\root\\Include\\KHR/khrplatform.h"









































































































#line 107 "E:\\Butterscotch\\build-tools-win10mobile\\angle\\root\\Include\\KHR/khrplatform.h"








    



#line 120 "E:\\Butterscotch\\build-tools-win10mobile\\angle\\root\\Include\\KHR/khrplatform.h"








#line 129 "E:\\Butterscotch\\build-tools-win10mobile\\angle\\root\\Include\\KHR/khrplatform.h"

#line 131 "E:\\Butterscotch\\build-tools-win10mobile\\angle\\root\\Include\\KHR/khrplatform.h"


















#line 150 "E:\\Butterscotch\\build-tools-win10mobile\\angle\\root\\Include\\KHR/khrplatform.h"












#line 163 "E:\\Butterscotch\\build-tools-win10mobile\\angle\\root\\Include\\KHR/khrplatform.h"




typedef __int32                 khronos_int32_t;
typedef unsigned __int32        khronos_uint32_t;
typedef __int64                 khronos_int64_t;
typedef unsigned __int64        khronos_uint64_t;











































#line 215 "E:\\Butterscotch\\build-tools-win10mobile\\angle\\root\\Include\\KHR/khrplatform.h"





typedef signed   char          khronos_int8_t;
typedef unsigned char          khronos_uint8_t;
typedef signed   short int     khronos_int16_t;
typedef unsigned short int     khronos_uint16_t;












typedef signed   long  int     khronos_intptr_t;
typedef unsigned long  int     khronos_uintptr_t;
typedef signed   long  int     khronos_ssize_t;
typedef unsigned long  int     khronos_usize_t;
#line 241 "E:\\Butterscotch\\build-tools-win10mobile\\angle\\root\\Include\\KHR/khrplatform.h"





typedef          float         khronos_float_t;
#line 248 "E:\\Butterscotch\\build-tools-win10mobile\\angle\\root\\Include\\KHR/khrplatform.h"











typedef khronos_uint64_t       khronos_utime_nanoseconds_t;
typedef khronos_int64_t        khronos_stime_nanoseconds_t;
#line 262 "E:\\Butterscotch\\build-tools-win10mobile\\angle\\root\\Include\\KHR/khrplatform.h"






#line 269 "E:\\Butterscotch\\build-tools-win10mobile\\angle\\root\\Include\\KHR/khrplatform.h"







typedef enum {
    KHRONOS_FALSE = 0,
    KHRONOS_TRUE  = 1,
    KHRONOS_BOOLEAN_ENUM_FORCE_SIZE = 0x7FFFFFFF
} khronos_boolean_enum_t;

#line 283 "E:\\Butterscotch\\build-tools-win10mobile\\angle\\root\\Include\\KHR/khrplatform.h"
#line 21 "E:\\Butterscotch\\build-tools-win10mobile\\angle\\root\\Include\\GLES3/gl3platform.h"



#line 25 "E:\\Butterscotch\\build-tools-win10mobile\\angle\\root\\Include\\GLES3/gl3platform.h"



#line 29 "E:\\Butterscotch\\build-tools-win10mobile\\angle\\root\\Include\\GLES3/gl3platform.h"

#line 31 "E:\\Butterscotch\\build-tools-win10mobile\\angle\\root\\Include\\GLES3/gl3platform.h"
#line 40 "E:\\Butterscotch\\build-tools-win10mobile\\angle\\root\\Include\\GLES3/gl3.h"



#line 44 "E:\\Butterscotch\\build-tools-win10mobile\\angle\\root\\Include\\GLES3/gl3.h"
















typedef khronos_int8_t GLbyte;
typedef khronos_float_t GLclampf;
typedef khronos_int32_t GLfixed;
typedef short GLshort;
typedef unsigned short GLushort;
typedef void GLvoid;
typedef struct __GLsync *GLsync;
typedef khronos_int64_t GLint64;
typedef khronos_uint64_t GLuint64;
typedef unsigned int GLenum;
typedef unsigned int GLuint;
typedef char GLchar;
typedef khronos_float_t GLfloat;
typedef khronos_ssize_t GLsizeiptr;
typedef khronos_intptr_t GLintptr;
typedef unsigned int GLbitfield;
typedef int GLint;
typedef unsigned char GLboolean;
typedef int GLsizei;
typedef khronos_uint8_t GLubyte;













































































































































































































































































































typedef void (__stdcall* PFNGLACTIVETEXTUREPROC) (GLenum texture);
typedef void (__stdcall* PFNGLATTACHSHADERPROC) (GLuint program, GLuint shader);
typedef void (__stdcall* PFNGLBINDATTRIBLOCATIONPROC) (GLuint program, GLuint index, const GLchar *name);
typedef void (__stdcall* PFNGLBINDBUFFERPROC) (GLenum target, GLuint buffer);
typedef void (__stdcall* PFNGLBINDFRAMEBUFFERPROC) (GLenum target, GLuint framebuffer);
typedef void (__stdcall* PFNGLBINDRENDERBUFFERPROC) (GLenum target, GLuint renderbuffer);
typedef void (__stdcall* PFNGLBINDTEXTUREPROC) (GLenum target, GLuint texture);
typedef void (__stdcall* PFNGLBLENDCOLORPROC) (GLfloat red, GLfloat green, GLfloat blue, GLfloat alpha);
typedef void (__stdcall* PFNGLBLENDEQUATIONPROC) (GLenum mode);
typedef void (__stdcall* PFNGLBLENDEQUATIONSEPARATEPROC) (GLenum modeRGB, GLenum modeAlpha);
typedef void (__stdcall* PFNGLBLENDFUNCPROC) (GLenum sfactor, GLenum dfactor);
typedef void (__stdcall* PFNGLBLENDFUNCSEPARATEPROC) (GLenum sfactorRGB, GLenum dfactorRGB, GLenum sfactorAlpha, GLenum dfactorAlpha);
typedef void (__stdcall* PFNGLBUFFERDATAPROC) (GLenum target, GLsizeiptr size, const void *data, GLenum usage);
typedef void (__stdcall* PFNGLBUFFERSUBDATAPROC) (GLenum target, GLintptr offset, GLsizeiptr size, const void *data);
typedef GLenum (__stdcall* PFNGLCHECKFRAMEBUFFERSTATUSPROC) (GLenum target);
typedef void (__stdcall* PFNGLCLEARPROC) (GLbitfield mask);
typedef void (__stdcall* PFNGLCLEARCOLORPROC) (GLfloat red, GLfloat green, GLfloat blue, GLfloat alpha);
typedef void (__stdcall* PFNGLCLEARDEPTHFPROC) (GLfloat d);
typedef void (__stdcall* PFNGLCLEARSTENCILPROC) (GLint s);
typedef void (__stdcall* PFNGLCOLORMASKPROC) (GLboolean red, GLboolean green, GLboolean blue, GLboolean alpha);
typedef void (__stdcall* PFNGLCOMPILESHADERPROC) (GLuint shader);
typedef void (__stdcall* PFNGLCOMPRESSEDTEXIMAGE2DPROC) (GLenum target, GLint level, GLenum internalformat, GLsizei width, GLsizei height, GLint border, GLsizei imageSize, const void *data);
typedef void (__stdcall* PFNGLCOMPRESSEDTEXSUBIMAGE2DPROC) (GLenum target, GLint level, GLint xoffset, GLint yoffset, GLsizei width, GLsizei height, GLenum format, GLsizei imageSize, const void *data);
typedef void (__stdcall* PFNGLCOPYTEXIMAGE2DPROC) (GLenum target, GLint level, GLenum internalformat, GLint x, GLint y, GLsizei width, GLsizei height, GLint border);
typedef void (__stdcall* PFNGLCOPYTEXSUBIMAGE2DPROC) (GLenum target, GLint level, GLint xoffset, GLint yoffset, GLint x, GLint y, GLsizei width, GLsizei height);
typedef GLuint (__stdcall* PFNGLCREATEPROGRAMPROC) (void);
typedef GLuint (__stdcall* PFNGLCREATESHADERPROC) (GLenum type);
typedef void (__stdcall* PFNGLCULLFACEPROC) (GLenum mode);
typedef void (__stdcall* PFNGLDELETEBUFFERSPROC) (GLsizei n, const GLuint *buffers);
typedef void (__stdcall* PFNGLDELETEFRAMEBUFFERSPROC) (GLsizei n, const GLuint *framebuffers);
typedef void (__stdcall* PFNGLDELETEPROGRAMPROC) (GLuint program);
typedef void (__stdcall* PFNGLDELETERENDERBUFFERSPROC) (GLsizei n, const GLuint *renderbuffers);
typedef void (__stdcall* PFNGLDELETESHADERPROC) (GLuint shader);
typedef void (__stdcall* PFNGLDELETETEXTURESPROC) (GLsizei n, const GLuint *textures);
typedef void (__stdcall* PFNGLDEPTHFUNCPROC) (GLenum func);
typedef void (__stdcall* PFNGLDEPTHMASKPROC) (GLboolean flag);
typedef void (__stdcall* PFNGLDEPTHRANGEFPROC) (GLfloat n, GLfloat f);
typedef void (__stdcall* PFNGLDETACHSHADERPROC) (GLuint program, GLuint shader);
typedef void (__stdcall* PFNGLDISABLEPROC) (GLenum cap);
typedef void (__stdcall* PFNGLDISABLEVERTEXATTRIBARRAYPROC) (GLuint index);
typedef void (__stdcall* PFNGLDRAWARRAYSPROC) (GLenum mode, GLint first, GLsizei count);
typedef void (__stdcall* PFNGLDRAWELEMENTSPROC) (GLenum mode, GLsizei count, GLenum type, const void *indices);
typedef void (__stdcall* PFNGLENABLEPROC) (GLenum cap);
typedef void (__stdcall* PFNGLENABLEVERTEXATTRIBARRAYPROC) (GLuint index);
typedef void (__stdcall* PFNGLFINISHPROC) (void);
typedef void (__stdcall* PFNGLFLUSHPROC) (void);
typedef void (__stdcall* PFNGLFRAMEBUFFERRENDERBUFFERPROC) (GLenum target, GLenum attachment, GLenum renderbuffertarget, GLuint renderbuffer);
typedef void (__stdcall* PFNGLFRAMEBUFFERTEXTURE2DPROC) (GLenum target, GLenum attachment, GLenum textarget, GLuint texture, GLint level);
typedef void (__stdcall* PFNGLFRONTFACEPROC) (GLenum mode);
typedef void (__stdcall* PFNGLGENBUFFERSPROC) (GLsizei n, GLuint *buffers);
typedef void (__stdcall* PFNGLGENERATEMIPMAPPROC) (GLenum target);
typedef void (__stdcall* PFNGLGENFRAMEBUFFERSPROC) (GLsizei n, GLuint *framebuffers);
typedef void (__stdcall* PFNGLGENRENDERBUFFERSPROC) (GLsizei n, GLuint *renderbuffers);
typedef void (__stdcall* PFNGLGENTEXTURESPROC) (GLsizei n, GLuint *textures);
typedef void (__stdcall* PFNGLGETACTIVEATTRIBPROC) (GLuint program, GLuint index, GLsizei bufSize, GLsizei *length, GLint *size, GLenum *type, GLchar *name);
typedef void (__stdcall* PFNGLGETACTIVEUNIFORMPROC) (GLuint program, GLuint index, GLsizei bufSize, GLsizei *length, GLint *size, GLenum *type, GLchar *name);
typedef void (__stdcall* PFNGLGETATTACHEDSHADERSPROC) (GLuint program, GLsizei maxCount, GLsizei *count, GLuint *shaders);
typedef GLint (__stdcall* PFNGLGETATTRIBLOCATIONPROC) (GLuint program, const GLchar *name);
typedef void (__stdcall* PFNGLGETBOOLEANVPROC) (GLenum pname, GLboolean *data);
typedef void (__stdcall* PFNGLGETBUFFERPARAMETERIVPROC) (GLenum target, GLenum pname, GLint *params);
typedef GLenum (__stdcall* PFNGLGETERRORPROC) (void);
typedef void (__stdcall* PFNGLGETFLOATVPROC) (GLenum pname, GLfloat *data);
typedef void (__stdcall* PFNGLGETFRAMEBUFFERATTACHMENTPARAMETERIVPROC) (GLenum target, GLenum attachment, GLenum pname, GLint *params);
typedef void (__stdcall* PFNGLGETINTEGERVPROC) (GLenum pname, GLint *data);
typedef void (__stdcall* PFNGLGETPROGRAMIVPROC) (GLuint program, GLenum pname, GLint *params);
typedef void (__stdcall* PFNGLGETPROGRAMINFOLOGPROC) (GLuint program, GLsizei bufSize, GLsizei *length, GLchar *infoLog);
typedef void (__stdcall* PFNGLGETRENDERBUFFERPARAMETERIVPROC) (GLenum target, GLenum pname, GLint *params);
typedef void (__stdcall* PFNGLGETSHADERIVPROC) (GLuint shader, GLenum pname, GLint *params);
typedef void (__stdcall* PFNGLGETSHADERINFOLOGPROC) (GLuint shader, GLsizei bufSize, GLsizei *length, GLchar *infoLog);
typedef void (__stdcall* PFNGLGETSHADERPRECISIONFORMATPROC) (GLenum shadertype, GLenum precisiontype, GLint *range, GLint *precision);
typedef void (__stdcall* PFNGLGETSHADERSOURCEPROC) (GLuint shader, GLsizei bufSize, GLsizei *length, GLchar *source);
typedef const GLubyte *(__stdcall* PFNGLGETSTRINGPROC) (GLenum name);
typedef void (__stdcall* PFNGLGETTEXPARAMETERFVPROC) (GLenum target, GLenum pname, GLfloat *params);
typedef void (__stdcall* PFNGLGETTEXPARAMETERIVPROC) (GLenum target, GLenum pname, GLint *params);
typedef void (__stdcall* PFNGLGETUNIFORMFVPROC) (GLuint program, GLint location, GLfloat *params);
typedef void (__stdcall* PFNGLGETUNIFORMIVPROC) (GLuint program, GLint location, GLint *params);
typedef GLint (__stdcall* PFNGLGETUNIFORMLOCATIONPROC) (GLuint program, const GLchar *name);
typedef void (__stdcall* PFNGLGETVERTEXATTRIBFVPROC) (GLuint index, GLenum pname, GLfloat *params);
typedef void (__stdcall* PFNGLGETVERTEXATTRIBIVPROC) (GLuint index, GLenum pname, GLint *params);
typedef void (__stdcall* PFNGLGETVERTEXATTRIBPOINTERVPROC) (GLuint index, GLenum pname, void **pointer);
typedef void (__stdcall* PFNGLHINTPROC) (GLenum target, GLenum mode);
typedef GLboolean (__stdcall* PFNGLISBUFFERPROC) (GLuint buffer);
typedef GLboolean (__stdcall* PFNGLISENABLEDPROC) (GLenum cap);
typedef GLboolean (__stdcall* PFNGLISFRAMEBUFFERPROC) (GLuint framebuffer);
typedef GLboolean (__stdcall* PFNGLISPROGRAMPROC) (GLuint program);
typedef GLboolean (__stdcall* PFNGLISRENDERBUFFERPROC) (GLuint renderbuffer);
typedef GLboolean (__stdcall* PFNGLISSHADERPROC) (GLuint shader);
typedef GLboolean (__stdcall* PFNGLISTEXTUREPROC) (GLuint texture);
typedef void (__stdcall* PFNGLLINEWIDTHPROC) (GLfloat width);
typedef void (__stdcall* PFNGLLINKPROGRAMPROC) (GLuint program);
typedef void (__stdcall* PFNGLPIXELSTOREIPROC) (GLenum pname, GLint param);
typedef void (__stdcall* PFNGLPOLYGONOFFSETPROC) (GLfloat factor, GLfloat units);
typedef void (__stdcall* PFNGLREADPIXELSPROC) (GLint x, GLint y, GLsizei width, GLsizei height, GLenum format, GLenum type, void *pixels);
typedef void (__stdcall* PFNGLRELEASESHADERCOMPILERPROC) (void);
typedef void (__stdcall* PFNGLRENDERBUFFERSTORAGEPROC) (GLenum target, GLenum internalformat, GLsizei width, GLsizei height);
typedef void (__stdcall* PFNGLSAMPLECOVERAGEPROC) (GLfloat value, GLboolean invert);
typedef void (__stdcall* PFNGLSCISSORPROC) (GLint x, GLint y, GLsizei width, GLsizei height);
typedef void (__stdcall* PFNGLSHADERBINARYPROC) (GLsizei count, const GLuint *shaders, GLenum binaryformat, const void *binary, GLsizei length);
typedef void (__stdcall* PFNGLSHADERSOURCEPROC) (GLuint shader, GLsizei count, const GLchar *const*string, const GLint *length);
typedef void (__stdcall* PFNGLSTENCILFUNCPROC) (GLenum func, GLint ref, GLuint mask);
typedef void (__stdcall* PFNGLSTENCILFUNCSEPARATEPROC) (GLenum face, GLenum func, GLint ref, GLuint mask);
typedef void (__stdcall* PFNGLSTENCILMASKPROC) (GLuint mask);
typedef void (__stdcall* PFNGLSTENCILMASKSEPARATEPROC) (GLenum face, GLuint mask);
typedef void (__stdcall* PFNGLSTENCILOPPROC) (GLenum fail, GLenum zfail, GLenum zpass);
typedef void (__stdcall* PFNGLSTENCILOPSEPARATEPROC) (GLenum face, GLenum sfail, GLenum dpfail, GLenum dppass);
typedef void (__stdcall* PFNGLTEXIMAGE2DPROC) (GLenum target, GLint level, GLint internalformat, GLsizei width, GLsizei height, GLint border, GLenum format, GLenum type, const void *pixels);
typedef void (__stdcall* PFNGLTEXPARAMETERFPROC) (GLenum target, GLenum pname, GLfloat param);
typedef void (__stdcall* PFNGLTEXPARAMETERFVPROC) (GLenum target, GLenum pname, const GLfloat *params);
typedef void (__stdcall* PFNGLTEXPARAMETERIPROC) (GLenum target, GLenum pname, GLint param);
typedef void (__stdcall* PFNGLTEXPARAMETERIVPROC) (GLenum target, GLenum pname, const GLint *params);
typedef void (__stdcall* PFNGLTEXSUBIMAGE2DPROC) (GLenum target, GLint level, GLint xoffset, GLint yoffset, GLsizei width, GLsizei height, GLenum format, GLenum type, const void *pixels);
typedef void (__stdcall* PFNGLUNIFORM1FPROC) (GLint location, GLfloat v0);
typedef void (__stdcall* PFNGLUNIFORM1FVPROC) (GLint location, GLsizei count, const GLfloat *value);
typedef void (__stdcall* PFNGLUNIFORM1IPROC) (GLint location, GLint v0);
typedef void (__stdcall* PFNGLUNIFORM1IVPROC) (GLint location, GLsizei count, const GLint *value);
typedef void (__stdcall* PFNGLUNIFORM2FPROC) (GLint location, GLfloat v0, GLfloat v1);
typedef void (__stdcall* PFNGLUNIFORM2FVPROC) (GLint location, GLsizei count, const GLfloat *value);
typedef void (__stdcall* PFNGLUNIFORM2IPROC) (GLint location, GLint v0, GLint v1);
typedef void (__stdcall* PFNGLUNIFORM2IVPROC) (GLint location, GLsizei count, const GLint *value);
typedef void (__stdcall* PFNGLUNIFORM3FPROC) (GLint location, GLfloat v0, GLfloat v1, GLfloat v2);
typedef void (__stdcall* PFNGLUNIFORM3FVPROC) (GLint location, GLsizei count, const GLfloat *value);
typedef void (__stdcall* PFNGLUNIFORM3IPROC) (GLint location, GLint v0, GLint v1, GLint v2);
typedef void (__stdcall* PFNGLUNIFORM3IVPROC) (GLint location, GLsizei count, const GLint *value);
typedef void (__stdcall* PFNGLUNIFORM4FPROC) (GLint location, GLfloat v0, GLfloat v1, GLfloat v2, GLfloat v3);
typedef void (__stdcall* PFNGLUNIFORM4FVPROC) (GLint location, GLsizei count, const GLfloat *value);
typedef void (__stdcall* PFNGLUNIFORM4IPROC) (GLint location, GLint v0, GLint v1, GLint v2, GLint v3);
typedef void (__stdcall* PFNGLUNIFORM4IVPROC) (GLint location, GLsizei count, const GLint *value);
typedef void (__stdcall* PFNGLUNIFORMMATRIX2FVPROC) (GLint location, GLsizei count, GLboolean transpose, const GLfloat *value);
typedef void (__stdcall* PFNGLUNIFORMMATRIX3FVPROC) (GLint location, GLsizei count, GLboolean transpose, const GLfloat *value);
typedef void (__stdcall* PFNGLUNIFORMMATRIX4FVPROC) (GLint location, GLsizei count, GLboolean transpose, const GLfloat *value);
typedef void (__stdcall* PFNGLUSEPROGRAMPROC) (GLuint program);
typedef void (__stdcall* PFNGLVALIDATEPROGRAMPROC) (GLuint program);
typedef void (__stdcall* PFNGLVERTEXATTRIB1FPROC) (GLuint index, GLfloat x);
typedef void (__stdcall* PFNGLVERTEXATTRIB1FVPROC) (GLuint index, const GLfloat *v);
typedef void (__stdcall* PFNGLVERTEXATTRIB2FPROC) (GLuint index, GLfloat x, GLfloat y);
typedef void (__stdcall* PFNGLVERTEXATTRIB2FVPROC) (GLuint index, const GLfloat *v);
typedef void (__stdcall* PFNGLVERTEXATTRIB3FPROC) (GLuint index, GLfloat x, GLfloat y, GLfloat z);
typedef void (__stdcall* PFNGLVERTEXATTRIB3FVPROC) (GLuint index, const GLfloat *v);
typedef void (__stdcall* PFNGLVERTEXATTRIB4FPROC) (GLuint index, GLfloat x, GLfloat y, GLfloat z, GLfloat w);
typedef void (__stdcall* PFNGLVERTEXATTRIB4FVPROC) (GLuint index, const GLfloat *v);
typedef void (__stdcall* PFNGLVERTEXATTRIBPOINTERPROC) (GLuint index, GLint size, GLenum type, GLboolean normalized, GLsizei stride, const void *pointer);
typedef void (__stdcall* PFNGLVIEWPORTPROC) (GLint x, GLint y, GLsizei width, GLsizei height);
















































































































































#line 668 "E:\\Butterscotch\\build-tools-win10mobile\\angle\\root\\Include\\GLES3/gl3.h"



typedef unsigned short GLhalf;

































































































































































































































































































































typedef void (__stdcall* PFNGLREADBUFFERPROC) (GLenum src);
typedef void (__stdcall* PFNGLDRAWRANGEELEMENTSPROC) (GLenum mode, GLuint start, GLuint end, GLsizei count, GLenum type, const void *indices);
typedef void (__stdcall* PFNGLTEXIMAGE3DPROC) (GLenum target, GLint level, GLint internalformat, GLsizei width, GLsizei height, GLsizei depth, GLint border, GLenum format, GLenum type, const void *pixels);
typedef void (__stdcall* PFNGLTEXSUBIMAGE3DPROC) (GLenum target, GLint level, GLint xoffset, GLint yoffset, GLint zoffset, GLsizei width, GLsizei height, GLsizei depth, GLenum format, GLenum type, const void *pixels);
typedef void (__stdcall* PFNGLCOPYTEXSUBIMAGE3DPROC) (GLenum target, GLint level, GLint xoffset, GLint yoffset, GLint zoffset, GLint x, GLint y, GLsizei width, GLsizei height);
typedef void (__stdcall* PFNGLCOMPRESSEDTEXIMAGE3DPROC) (GLenum target, GLint level, GLenum internalformat, GLsizei width, GLsizei height, GLsizei depth, GLint border, GLsizei imageSize, const void *data);
typedef void (__stdcall* PFNGLCOMPRESSEDTEXSUBIMAGE3DPROC) (GLenum target, GLint level, GLint xoffset, GLint yoffset, GLint zoffset, GLsizei width, GLsizei height, GLsizei depth, GLenum format, GLsizei imageSize, const void *data);
typedef void (__stdcall* PFNGLGENQUERIESPROC) (GLsizei n, GLuint *ids);
typedef void (__stdcall* PFNGLDELETEQUERIESPROC) (GLsizei n, const GLuint *ids);
typedef GLboolean (__stdcall* PFNGLISQUERYPROC) (GLuint id);
typedef void (__stdcall* PFNGLBEGINQUERYPROC) (GLenum target, GLuint id);
typedef void (__stdcall* PFNGLENDQUERYPROC) (GLenum target);
typedef void (__stdcall* PFNGLGETQUERYIVPROC) (GLenum target, GLenum pname, GLint *params);
typedef void (__stdcall* PFNGLGETQUERYOBJECTUIVPROC) (GLuint id, GLenum pname, GLuint *params);
typedef GLboolean (__stdcall* PFNGLUNMAPBUFFERPROC) (GLenum target);
typedef void (__stdcall* PFNGLGETBUFFERPOINTERVPROC) (GLenum target, GLenum pname, void **params);
typedef void (__stdcall* PFNGLDRAWBUFFERSPROC) (GLsizei n, const GLenum *bufs);
typedef void (__stdcall* PFNGLUNIFORMMATRIX2X3FVPROC) (GLint location, GLsizei count, GLboolean transpose, const GLfloat *value);
typedef void (__stdcall* PFNGLUNIFORMMATRIX3X2FVPROC) (GLint location, GLsizei count, GLboolean transpose, const GLfloat *value);
typedef void (__stdcall* PFNGLUNIFORMMATRIX2X4FVPROC) (GLint location, GLsizei count, GLboolean transpose, const GLfloat *value);
typedef void (__stdcall* PFNGLUNIFORMMATRIX4X2FVPROC) (GLint location, GLsizei count, GLboolean transpose, const GLfloat *value);
typedef void (__stdcall* PFNGLUNIFORMMATRIX3X4FVPROC) (GLint location, GLsizei count, GLboolean transpose, const GLfloat *value);
typedef void (__stdcall* PFNGLUNIFORMMATRIX4X3FVPROC) (GLint location, GLsizei count, GLboolean transpose, const GLfloat *value);
typedef void (__stdcall* PFNGLBLITFRAMEBUFFERPROC) (GLint srcX0, GLint srcY0, GLint srcX1, GLint srcY1, GLint dstX0, GLint dstY0, GLint dstX1, GLint dstY1, GLbitfield mask, GLenum filter);
typedef void (__stdcall* PFNGLRENDERBUFFERSTORAGEMULTISAMPLEPROC) (GLenum target, GLsizei samples, GLenum internalformat, GLsizei width, GLsizei height);
typedef void (__stdcall* PFNGLFRAMEBUFFERTEXTURELAYERPROC) (GLenum target, GLenum attachment, GLuint texture, GLint level, GLint layer);
typedef void *(__stdcall* PFNGLMAPBUFFERRANGEPROC) (GLenum target, GLintptr offset, GLsizeiptr length, GLbitfield access);
typedef void (__stdcall* PFNGLFLUSHMAPPEDBUFFERRANGEPROC) (GLenum target, GLintptr offset, GLsizeiptr length);
typedef void (__stdcall* PFNGLBINDVERTEXARRAYPROC) (GLuint array);
typedef void (__stdcall* PFNGLDELETEVERTEXARRAYSPROC) (GLsizei n, const GLuint *arrays);
typedef void (__stdcall* PFNGLGENVERTEXARRAYSPROC) (GLsizei n, GLuint *arrays);
typedef GLboolean (__stdcall* PFNGLISVERTEXARRAYPROC) (GLuint array);
typedef void (__stdcall* PFNGLGETINTEGERI_VPROC) (GLenum target, GLuint index, GLint *data);
typedef void (__stdcall* PFNGLBEGINTRANSFORMFEEDBACKPROC) (GLenum primitiveMode);
typedef void (__stdcall* PFNGLENDTRANSFORMFEEDBACKPROC) (void);
typedef void (__stdcall* PFNGLBINDBUFFERRANGEPROC) (GLenum target, GLuint index, GLuint buffer, GLintptr offset, GLsizeiptr size);
typedef void (__stdcall* PFNGLBINDBUFFERBASEPROC) (GLenum target, GLuint index, GLuint buffer);
typedef void (__stdcall* PFNGLTRANSFORMFEEDBACKVARYINGSPROC) (GLuint program, GLsizei count, const GLchar *const*varyings, GLenum bufferMode);
typedef void (__stdcall* PFNGLGETTRANSFORMFEEDBACKVARYINGPROC) (GLuint program, GLuint index, GLsizei bufSize, GLsizei *length, GLsizei *size, GLenum *type, GLchar *name);
typedef void (__stdcall* PFNGLVERTEXATTRIBIPOINTERPROC) (GLuint index, GLint size, GLenum type, GLsizei stride, const void *pointer);
typedef void (__stdcall* PFNGLGETVERTEXATTRIBIIVPROC) (GLuint index, GLenum pname, GLint *params);
typedef void (__stdcall* PFNGLGETVERTEXATTRIBIUIVPROC) (GLuint index, GLenum pname, GLuint *params);
typedef void (__stdcall* PFNGLVERTEXATTRIBI4IPROC) (GLuint index, GLint x, GLint y, GLint z, GLint w);
typedef void (__stdcall* PFNGLVERTEXATTRIBI4UIPROC) (GLuint index, GLuint x, GLuint y, GLuint z, GLuint w);
typedef void (__stdcall* PFNGLVERTEXATTRIBI4IVPROC) (GLuint index, const GLint *v);
typedef void (__stdcall* PFNGLVERTEXATTRIBI4UIVPROC) (GLuint index, const GLuint *v);
typedef void (__stdcall* PFNGLGETUNIFORMUIVPROC) (GLuint program, GLint location, GLuint *params);
typedef GLint (__stdcall* PFNGLGETFRAGDATALOCATIONPROC) (GLuint program, const GLchar *name);
typedef void (__stdcall* PFNGLUNIFORM1UIPROC) (GLint location, GLuint v0);
typedef void (__stdcall* PFNGLUNIFORM2UIPROC) (GLint location, GLuint v0, GLuint v1);
typedef void (__stdcall* PFNGLUNIFORM3UIPROC) (GLint location, GLuint v0, GLuint v1, GLuint v2);
typedef void (__stdcall* PFNGLUNIFORM4UIPROC) (GLint location, GLuint v0, GLuint v1, GLuint v2, GLuint v3);
typedef void (__stdcall* PFNGLUNIFORM1UIVPROC) (GLint location, GLsizei count, const GLuint *value);
typedef void (__stdcall* PFNGLUNIFORM2UIVPROC) (GLint location, GLsizei count, const GLuint *value);
typedef void (__stdcall* PFNGLUNIFORM3UIVPROC) (GLint location, GLsizei count, const GLuint *value);
typedef void (__stdcall* PFNGLUNIFORM4UIVPROC) (GLint location, GLsizei count, const GLuint *value);
typedef void (__stdcall* PFNGLCLEARBUFFERIVPROC) (GLenum buffer, GLint drawbuffer, const GLint *value);
typedef void (__stdcall* PFNGLCLEARBUFFERUIVPROC) (GLenum buffer, GLint drawbuffer, const GLuint *value);
typedef void (__stdcall* PFNGLCLEARBUFFERFVPROC) (GLenum buffer, GLint drawbuffer, const GLfloat *value);
typedef void (__stdcall* PFNGLCLEARBUFFERFIPROC) (GLenum buffer, GLint drawbuffer, GLfloat depth, GLint stencil);
typedef const GLubyte *(__stdcall* PFNGLGETSTRINGIPROC) (GLenum name, GLuint index);
typedef void (__stdcall* PFNGLCOPYBUFFERSUBDATAPROC) (GLenum readTarget, GLenum writeTarget, GLintptr readOffset, GLintptr writeOffset, GLsizeiptr size);
typedef void (__stdcall* PFNGLGETUNIFORMINDICESPROC) (GLuint program, GLsizei uniformCount, const GLchar *const*uniformNames, GLuint *uniformIndices);
typedef void (__stdcall* PFNGLGETACTIVEUNIFORMSIVPROC) (GLuint program, GLsizei uniformCount, const GLuint *uniformIndices, GLenum pname, GLint *params);
typedef GLuint (__stdcall* PFNGLGETUNIFORMBLOCKINDEXPROC) (GLuint program, const GLchar *uniformBlockName);
typedef void (__stdcall* PFNGLGETACTIVEUNIFORMBLOCKIVPROC) (GLuint program, GLuint uniformBlockIndex, GLenum pname, GLint *params);
typedef void (__stdcall* PFNGLGETACTIVEUNIFORMBLOCKNAMEPROC) (GLuint program, GLuint uniformBlockIndex, GLsizei bufSize, GLsizei *length, GLchar *uniformBlockName);
typedef void (__stdcall* PFNGLUNIFORMBLOCKBINDINGPROC) (GLuint program, GLuint uniformBlockIndex, GLuint uniformBlockBinding);
typedef void (__stdcall* PFNGLDRAWARRAYSINSTANCEDPROC) (GLenum mode, GLint first, GLsizei count, GLsizei instancecount);
typedef void (__stdcall* PFNGLDRAWELEMENTSINSTANCEDPROC) (GLenum mode, GLsizei count, GLenum type, const void *indices, GLsizei instancecount);
typedef GLsync (__stdcall* PFNGLFENCESYNCPROC) (GLenum condition, GLbitfield flags);
typedef GLboolean (__stdcall* PFNGLISSYNCPROC) (GLsync sync);
typedef void (__stdcall* PFNGLDELETESYNCPROC) (GLsync sync);
typedef GLenum (__stdcall* PFNGLCLIENTWAITSYNCPROC) (GLsync sync, GLbitfield flags, GLuint64 timeout);
typedef void (__stdcall* PFNGLWAITSYNCPROC) (GLsync sync, GLbitfield flags, GLuint64 timeout);
typedef void (__stdcall* PFNGLGETINTEGER64VPROC) (GLenum pname, GLint64 *data);
typedef void (__stdcall* PFNGLGETSYNCIVPROC) (GLsync sync, GLenum pname, GLsizei bufSize, GLsizei *length, GLint *values);
typedef void (__stdcall* PFNGLGETINTEGER64I_VPROC) (GLenum target, GLuint index, GLint64 *data);
typedef void (__stdcall* PFNGLGETBUFFERPARAMETERI64VPROC) (GLenum target, GLenum pname, GLint64 *params);
typedef void (__stdcall* PFNGLGENSAMPLERSPROC) (GLsizei count, GLuint *samplers);
typedef void (__stdcall* PFNGLDELETESAMPLERSPROC) (GLsizei count, const GLuint *samplers);
typedef GLboolean (__stdcall* PFNGLISSAMPLERPROC) (GLuint sampler);
typedef void (__stdcall* PFNGLBINDSAMPLERPROC) (GLuint unit, GLuint sampler);
typedef void (__stdcall* PFNGLSAMPLERPARAMETERIPROC) (GLuint sampler, GLenum pname, GLint param);
typedef void (__stdcall* PFNGLSAMPLERPARAMETERIVPROC) (GLuint sampler, GLenum pname, const GLint *param);
typedef void (__stdcall* PFNGLSAMPLERPARAMETERFPROC) (GLuint sampler, GLenum pname, GLfloat param);
typedef void (__stdcall* PFNGLSAMPLERPARAMETERFVPROC) (GLuint sampler, GLenum pname, const GLfloat *param);
typedef void (__stdcall* PFNGLGETSAMPLERPARAMETERIVPROC) (GLuint sampler, GLenum pname, GLint *params);
typedef void (__stdcall* PFNGLGETSAMPLERPARAMETERFVPROC) (GLuint sampler, GLenum pname, GLfloat *params);
typedef void (__stdcall* PFNGLVERTEXATTRIBDIVISORPROC) (GLuint index, GLuint divisor);
typedef void (__stdcall* PFNGLBINDTRANSFORMFEEDBACKPROC) (GLenum target, GLuint id);
typedef void (__stdcall* PFNGLDELETETRANSFORMFEEDBACKSPROC) (GLsizei n, const GLuint *ids);
typedef void (__stdcall* PFNGLGENTRANSFORMFEEDBACKSPROC) (GLsizei n, GLuint *ids);
typedef GLboolean (__stdcall* PFNGLISTRANSFORMFEEDBACKPROC) (GLuint id);
typedef void (__stdcall* PFNGLPAUSETRANSFORMFEEDBACKPROC) (void);
typedef void (__stdcall* PFNGLRESUMETRANSFORMFEEDBACKPROC) (void);
typedef void (__stdcall* PFNGLGETPROGRAMBINARYPROC) (GLuint program, GLsizei bufSize, GLsizei *length, GLenum *binaryFormat, void *binary);
typedef void (__stdcall* PFNGLPROGRAMBINARYPROC) (GLuint program, GLenum binaryFormat, const void *binary, GLsizei length);
typedef void (__stdcall* PFNGLPROGRAMPARAMETERIPROC) (GLuint program, GLenum pname, GLint value);
typedef void (__stdcall* PFNGLINVALIDATEFRAMEBUFFERPROC) (GLenum target, GLsizei numAttachments, const GLenum *attachments);
typedef void (__stdcall* PFNGLINVALIDATESUBFRAMEBUFFERPROC) (GLenum target, GLsizei numAttachments, const GLenum *attachments, GLint x, GLint y, GLsizei width, GLsizei height);
typedef void (__stdcall* PFNGLTEXSTORAGE2DPROC) (GLenum target, GLsizei levels, GLenum internalformat, GLsizei width, GLsizei height);
typedef void (__stdcall* PFNGLTEXSTORAGE3DPROC) (GLenum target, GLsizei levels, GLenum internalformat, GLsizei width, GLsizei height, GLsizei depth);
typedef void (__stdcall* PFNGLGETINTERNALFORMATIVPROC) (GLenum target, GLenum internalformat, GLenum pname, GLsizei bufSize, GLint *params);










































































































#line 1204 "E:\\Butterscotch\\build-tools-win10mobile\\angle\\root\\Include\\GLES3/gl3.h"





#line 1210 "E:\\Butterscotch\\build-tools-win10mobile\\angle\\root\\Include\\GLES3/gl3.h"
#line 2 "E:\\Butterscotch\\build-tools-win10mobile\\gltest.c"
void test(void){ glBindFramebuffer(0x8D40, 0); }
