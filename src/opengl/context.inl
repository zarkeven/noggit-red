// This file is part of Noggit3, licensed under GNU General Public License (version 3).

#ifndef NOGGIT_CONTEXT_INL
#define NOGGIT_CONTEXT_INL

#include <opengl/context.hpp>
#include <noggit/Log.h>
#include <glm/vec2.hpp>
#include <QtOpenGLExtensions/QOpenGLExtensions>
#include <QtGui/QOpenGLFunctions>
#include <util/CurrentFunction.hpp>
#include <memory>


namespace
{
  std::size_t inside_gl_begin_end = 0;

  struct buffer_data_request
  {
    GLenum target = 0;
    GLuint buffer = 0;
  };

  thread_local buffer_data_request tl_last_buffer_data_request = {};

  struct buffer_data_request_scope
  {
    buffer_data_request_scope(GLenum target, GLuint buffer)
      : _prev(tl_last_buffer_data_request)
    {
      tl_last_buffer_data_request = { target, buffer };
    }

    ~buffer_data_request_scope()
    {
      tl_last_buffer_data_request = _prev;
    }

  private:
    buffer_data_request _prev;
  };

  static char const* gl_buffer_target_name(GLenum target)
  {
    switch (target)
    {
      case GL_ARRAY_BUFFER: return "GL_ARRAY_BUFFER";
      case GL_ATOMIC_COUNTER_BUFFER: return "GL_ATOMIC_COUNTER_BUFFER";
      case GL_COPY_READ_BUFFER: return "GL_COPY_READ_BUFFER";
      case GL_COPY_WRITE_BUFFER: return "GL_COPY_WRITE_BUFFER";
      case GL_DISPATCH_INDIRECT_BUFFER: return "GL_DISPATCH_INDIRECT_BUFFER";
      case GL_DRAW_INDIRECT_BUFFER: return "GL_DRAW_INDIRECT_BUFFER";
      case GL_ELEMENT_ARRAY_BUFFER: return "GL_ELEMENT_ARRAY_BUFFER";
      case GL_PIXEL_PACK_BUFFER: return "GL_PIXEL_PACK_BUFFER";
      case GL_PIXEL_UNPACK_BUFFER: return "GL_PIXEL_UNPACK_BUFFER";
      case GL_SHADER_STORAGE_BUFFER: return "GL_SHADER_STORAGE_BUFFER";
      case GL_TEXTURE_BUFFER: return "GL_TEXTURE_BUFFER";
      case GL_TRANSFORM_FEEDBACK_BUFFER: return "GL_TRANSFORM_FEEDBACK_BUFFER";
      case GL_UNIFORM_BUFFER: return "GL_UNIFORM_BUFFER";
      default: return "UNKNOWN_BUFFER_TARGET";
    }
  }

  static GLenum gl_buffer_target_binding_enum(GLenum target)
  {
    switch (target)
    {
      case GL_ARRAY_BUFFER: return GL_ARRAY_BUFFER_BINDING;
      case GL_ATOMIC_COUNTER_BUFFER: return GL_ATOMIC_COUNTER_BUFFER_BINDING;
      case GL_COPY_READ_BUFFER: return GL_COPY_READ_BUFFER_BINDING;
      case GL_COPY_WRITE_BUFFER: return GL_COPY_WRITE_BUFFER_BINDING;
      case GL_DISPATCH_INDIRECT_BUFFER: return GL_DISPATCH_INDIRECT_BUFFER_BINDING;
      case GL_DRAW_INDIRECT_BUFFER: return GL_DRAW_INDIRECT_BUFFER_BINDING;
      case GL_ELEMENT_ARRAY_BUFFER: return GL_ELEMENT_ARRAY_BUFFER_BINDING;
      case GL_PIXEL_PACK_BUFFER: return GL_PIXEL_PACK_BUFFER_BINDING;
      case GL_PIXEL_UNPACK_BUFFER: return GL_PIXEL_UNPACK_BUFFER_BINDING;
      case GL_SHADER_STORAGE_BUFFER: return GL_SHADER_STORAGE_BUFFER_BINDING;
      case GL_TEXTURE_BUFFER: return GL_TEXTURE_BUFFER_BINDING;
      case GL_TRANSFORM_FEEDBACK_BUFFER: return GL_TRANSFORM_FEEDBACK_BUFFER_BINDING;
      case GL_UNIFORM_BUFFER: return GL_UNIFORM_BUFFER_BINDING;
      default: return 0;
    }
  }

  template<typename Extension> struct extension_traits;
  template<> struct extension_traits<QOpenGLExtension_ARB_vertex_program>
  {
    static constexpr char const* const name = "GL_ARB_vertex_program";
  };

  // Each drain of glGetError() is a driver round-trip, and this guard is
  // constructed around every single wrapped GL call. Scenes that issue tens of
  // thousands of draws/binds per frame spend the majority of their frame time
  // here, so NOGGIT_DO_NOT_CHECK_FOR_OPENGL_ERRORS compiles the validation out
  // entirely rather than relying on a correct #ifndef at all ~117 call sites.
  struct verify_context_and_check_for_gl_errors
  {
    template<typename ExtraInfo> verify_context_and_check_for_gl_errors
      ( QOpenGLContext* current_context
      , char const* function
      , [[maybe_unused]] ExtraInfo&& extra_info
      )
      : _current_context (current_context)
      , _function (function)
#ifndef NOGGIT_DO_NOT_CHECK_FOR_OPENGL_ERRORS
      , _extra_info (extra_info)
#endif
    {
#ifndef NOGGIT_DO_NOT_CHECK_FOR_OPENGL_ERRORS
      if (!_current_context)
      {
        throw std::runtime_error (std::string(_function) + ": called without active OpenGL context: no context at all");
      }
      if (!_current_context->isValid())
      {
        throw std::runtime_error (std::string(_function) + ": called without active OpenGL context: invalid");
      }
      if (QOpenGLContext::currentContext() != _current_context)
      {
        throw std::runtime_error (std::string(_function) + ": called without active OpenGL context: not current context");
      }

      // Clear pre-existing GL errors so we only attribute errors
      // created by the wrapped OpenGL call to this function name.
      // (glGetError() is sticky until drained.)
      while (glGetError())
      {
      }
#endif
    }
    verify_context_and_check_for_gl_errors (QOpenGLContext* current_context, char const* function)
      : verify_context_and_check_for_gl_errors (current_context, function, &verify_context_and_check_for_gl_errors::no_extra_info)
    {}

    template<typename Functions>
    Functions* version_functions() const
    {
      Functions* f (_current_context->versionFunctions<Functions>());
      if (!f)
      {
        throw std::runtime_error (std::string(_function) + ": requires OpenGL functions for version " + typeid (Functions).name());
      }
      return f;
    }
    template<typename Extension>
    std::unique_ptr<Extension> extension_functions() const
    {
      if (!_current_context->hasExtension (extension_traits<Extension>::name))
      {
        throw std::runtime_error (std::string(_function) + ": requires OpenGL extension " + extension_traits<Extension>::name);
      }
      std::unique_ptr<Extension> functions (new Extension());
      functions->initializeOpenGLFunctions();
      return functions;
    }

    QOpenGLContext* _current_context;
    char const* _function;
    static std::string no_extra_info() { return {}; }
#ifndef NOGGIT_DO_NOT_CHECK_FOR_OPENGL_ERRORS
    std::function<std::string()> _extra_info;
#endif

#ifdef NOGGIT_DO_NOT_CHECK_FOR_OPENGL_ERRORS
    ~verify_context_and_check_for_gl_errors() = default;
#else
    ~verify_context_and_check_for_gl_errors()
    {
      if (inside_gl_begin_end)
      {
        return;
      }

      std::string errors;
      std::size_t error_count = 0;
      while (GLenum error = glGetError())
      {
        if (error_count >= 10)
          break;

        switch (error)
        {
          case GL_INVALID_ENUM: errors += " GL_INVALID_ENUM"; break;
          case GL_INVALID_FRAMEBUFFER_OPERATION: errors += " GL_INVALID_FRAMEBUFFER_OPERATION"; break;
          case GL_INVALID_OPERATION: errors += " GL_INVALID_OPERATION"; break;
          case GL_INVALID_VALUE: errors += " GL_INVALID_VALUE"; break;
          case GL_OUT_OF_MEMORY: errors += " GL_OUT_OF_MEMORY"; break;
          case GL_STACK_OVERFLOW: errors += " GL_STACK_OVERFLOW"; break;
          case GL_STACK_UNDERFLOW: errors += " GL_STACK_UNDERFLOW"; break;
          case GL_TABLE_TOO_LARGE: errors += " GL_TABLE_TOO_LARGE"; break;
          default: errors += " UNKNOWN_ERROR (" + std::to_string(error) + ")"; break;
        }

        ++error_count;
      }

      if (error_count == 10 && glGetError())
      {
        errors += " and more...";
      }

      if (!errors.empty())
      {
        errors += _extra_info();
#ifndef NOGGIT_DO_NOT_THROW_ON_OPENGL_ERRORS
        LogError << _function << ":" + errors << std::endl;
#else
        throw std::runtime_error (_function + ":" + errors);
#endif
      }
    }
#endif

    verify_context_and_check_for_gl_errors (verify_context_and_check_for_gl_errors const&) = delete;
    verify_context_and_check_for_gl_errors (verify_context_and_check_for_gl_errors&&) = delete;
    verify_context_and_check_for_gl_errors& operator= (verify_context_and_check_for_gl_errors const&) = delete;
    verify_context_and_check_for_gl_errors& operator= (verify_context_and_check_for_gl_errors&&) = delete;
  };
}

bool OpenGL::context::has_extension(std::string const& name)
{
    return _current_context->hasExtension(QByteArray::fromStdString(name));
}

void OpenGL::context::enable (GLenum target)
{
#ifndef NOGGIT_DO_NOT_CHECK_FOR_OPENGL_ERRORS
  verify_context_and_check_for_gl_errors const _ (_current_context, NOGGIT_CURRENT_FUNCTION);
#endif
  return _current_context->functions()->glEnable (target);
}
void OpenGL::context::disable (GLenum target)
{
#ifndef NOGGIT_DO_NOT_CHECK_FOR_OPENGL_ERRORS
  verify_context_and_check_for_gl_errors const _ (_current_context, NOGGIT_CURRENT_FUNCTION);
#endif
  return _current_context->functions()->glDisable (target);
}
GLboolean OpenGL::context::isEnabled (GLenum target)
{
#ifndef NOGGIT_DO_NOT_CHECK_FOR_OPENGL_ERRORS
  verify_context_and_check_for_gl_errors const _ (_current_context, NOGGIT_CURRENT_FUNCTION);
#endif
  return _current_context->functions()->glIsEnabled (target);
}
void OpenGL::context::viewport (GLint x, GLint y, GLsizei width, GLsizei height)
{
#ifndef NOGGIT_DO_NOT_CHECK_FOR_OPENGL_ERRORS
  verify_context_and_check_for_gl_errors const _ (_current_context, NOGGIT_CURRENT_FUNCTION);
#endif
  return _current_context->functions()->glViewport (x, y, width, height);
}
void OpenGL::context::depthFunc (GLenum target)
{
#ifndef NOGGIT_DO_NOT_CHECK_FOR_OPENGL_ERRORS
  verify_context_and_check_for_gl_errors const _ (_current_context, NOGGIT_CURRENT_FUNCTION);
#endif
  return _current_context->functions()->glDepthFunc (target);
}
void OpenGL::context::depthMask (GLboolean mask)
{
#ifndef NOGGIT_DO_NOT_CHECK_FOR_OPENGL_ERRORS
  verify_context_and_check_for_gl_errors const _ (_current_context, NOGGIT_CURRENT_FUNCTION);
#endif
  return _current_context->functions()->glDepthMask (mask);
}
void OpenGL::context::blendFunc (GLenum sfactor, GLenum dfactor)
{
#ifndef NOGGIT_DO_NOT_CHECK_FOR_OPENGL_ERRORS
  verify_context_and_check_for_gl_errors const _ (_current_context, NOGGIT_CURRENT_FUNCTION);
#endif
  return _current_context->functions()->glBlendFunc (sfactor, dfactor);
}

void OpenGL::context::clear (GLenum target)
{
#ifndef NOGGIT_DO_NOT_CHECK_FOR_OPENGL_ERRORS
  verify_context_and_check_for_gl_errors const _ (_current_context, NOGGIT_CURRENT_FUNCTION);
#endif
  return _current_context->functions()->glClear (target);
}
void OpenGL::context::clearColor (GLfloat r, GLfloat g, GLfloat b, GLfloat a)
{
#ifndef NOGGIT_DO_NOT_CHECK_FOR_OPENGL_ERRORS
  verify_context_and_check_for_gl_errors const _ (_current_context, NOGGIT_CURRENT_FUNCTION);
#endif
  return _current_context->functions()->glClearColor (r, g, b, a);
}

void OpenGL::context::readBuffer (GLenum target)
{
#ifndef NOGGIT_DO_NOT_CHECK_FOR_OPENGL_ERRORS
  verify_context_and_check_for_gl_errors const _ (_current_context, NOGGIT_CURRENT_FUNCTION);
#endif
  return _4_1_core_func->glReadBuffer (target);
}
void OpenGL::context::readPixels (GLint x, GLint y, GLsizei width, GLsizei height, GLenum format, GLenum type, GLvoid* data)
{
#ifndef NOGGIT_DO_NOT_CHECK_FOR_OPENGL_ERRORS
  verify_context_and_check_for_gl_errors const _ (_current_context, NOGGIT_CURRENT_FUNCTION);
#endif
  return _current_context->functions()->glReadPixels (x, y, width, height, format, type, data);
}

void OpenGL::context::lineWidth (GLfloat width)
{
#ifndef NOGGIT_DO_NOT_CHECK_FOR_OPENGL_ERRORS
  verify_context_and_check_for_gl_errors const _ (_current_context, NOGGIT_CURRENT_FUNCTION);
#endif
  return _current_context->functions()->glLineWidth (width);
}

void OpenGL::context::pointParameterf (GLenum pname, GLfloat param)
{
#ifndef NOGGIT_DO_NOT_CHECK_FOR_OPENGL_ERRORS
  verify_context_and_check_for_gl_errors const _ (_current_context, NOGGIT_CURRENT_FUNCTION);
#endif
  return _4_1_core_func->glPointParameterf (pname, param);
}
void OpenGL::context::pointParameteri (GLenum pname, GLint param)
{
#ifndef NOGGIT_DO_NOT_CHECK_FOR_OPENGL_ERRORS
  verify_context_and_check_for_gl_errors const _ (_current_context, NOGGIT_CURRENT_FUNCTION);
#endif
  return _4_1_core_func->glPointParameteri (pname, param);
}
void OpenGL::context::pointParameterfv (GLenum pname, GLfloat const* param)
{
#ifndef NOGGIT_DO_NOT_CHECK_FOR_OPENGL_ERRORS
  verify_context_and_check_for_gl_errors const _ (_current_context, NOGGIT_CURRENT_FUNCTION);
#endif
  return _4_1_core_func->glPointParameterfv (pname, param);
}
void OpenGL::context::pointParameteriv (GLenum pname, GLint const* param)
{
#ifndef NOGGIT_DO_NOT_CHECK_FOR_OPENGL_ERRORS
  verify_context_and_check_for_gl_errors const _ (_current_context, NOGGIT_CURRENT_FUNCTION);
#endif
  return _4_1_core_func->glPointParameteriv (pname, param);
}
void OpenGL::context::pointSize (GLfloat size)
{
#ifndef NOGGIT_DO_NOT_CHECK_FOR_OPENGL_ERRORS
  verify_context_and_check_for_gl_errors const _ (_current_context, NOGGIT_CURRENT_FUNCTION);
#endif
  return _4_1_core_func->glPointSize (size);
}

void OpenGL::context::hint (GLenum target, GLenum mode)
{
#ifndef NOGGIT_DO_NOT_CHECK_FOR_OPENGL_ERRORS
  verify_context_and_check_for_gl_errors const _ (_current_context, NOGGIT_CURRENT_FUNCTION);
#endif
  return _current_context->functions()->glHint (target, mode);
}
void OpenGL::context::polygonMode (GLenum face, GLenum mode)
{
#ifndef NOGGIT_DO_NOT_CHECK_FOR_OPENGL_ERRORS
  verify_context_and_check_for_gl_errors const _ (_current_context, NOGGIT_CURRENT_FUNCTION);
#endif
  return _4_1_core_func->glPolygonMode (face, mode);
}

void OpenGL::context::genTextures (GLuint count, GLuint* textures)
{
#ifndef NOGGIT_DO_NOT_CHECK_FOR_OPENGL_ERRORS
  verify_context_and_check_for_gl_errors const _ (_current_context, NOGGIT_CURRENT_FUNCTION);
#endif
  return _current_context->functions()->glGenTextures (count, textures);
}
void OpenGL::context::deleteTextures (GLuint count, GLuint* textures)
{
#ifndef NOGGIT_DO_NOT_CHECK_FOR_OPENGL_ERRORS
  verify_context_and_check_for_gl_errors const _ (_current_context, NOGGIT_CURRENT_FUNCTION);
#endif
  return _current_context->functions()->glDeleteTextures (count, textures);
}
void OpenGL::context::bindTexture (GLenum target, GLuint texture)
{
#ifndef NOGGIT_DO_NOT_CHECK_FOR_OPENGL_ERRORS
  verify_context_and_check_for_gl_errors const _ (_current_context, NOGGIT_CURRENT_FUNCTION);
#endif
  return _current_context->functions()->glBindTexture (target, texture);
}
void OpenGL::context::texImage2D (GLenum target, GLint level, GLint internal_format, GLsizei width, GLsizei height, GLint border, GLenum format, GLenum type, GLvoid const* data)
{
#ifndef NOGGIT_DO_NOT_CHECK_FOR_OPENGL_ERRORS
  verify_context_and_check_for_gl_errors const _ (_current_context, NOGGIT_CURRENT_FUNCTION);
#endif
  return _current_context->functions()->glTexImage2D (target, level, internal_format, width, height, border, format, type, data);
}
void OpenGL::context::copyTexImage2D (GLenum target, GLint level, GLenum internal_format, GLint x, GLint y, GLsizei width, GLsizei height, GLint border)
{
#ifndef NOGGIT_DO_NOT_CHECK_FOR_OPENGL_ERRORS
  verify_context_and_check_for_gl_errors const _ (_current_context, NOGGIT_CURRENT_FUNCTION);
#endif
  return _current_context->functions()->glCopyTexImage2D (target, level, internal_format, x, y, width, height, border);
}
void OpenGL::context::copyTexSubImage2D (GLenum target, GLint level, GLint xoffset, GLint yoffset, GLint x, GLint y, GLsizei width, GLsizei height)
{
#ifndef NOGGIT_DO_NOT_CHECK_FOR_OPENGL_ERRORS
  verify_context_and_check_for_gl_errors const _ (_current_context, NOGGIT_CURRENT_FUNCTION);
#endif
  return _current_context->functions()->glCopyTexSubImage2D (target, level, xoffset, yoffset, x, y, width, height);
}
void OpenGL::context::texSubImage2D(GLenum target,
                                    GLint level,
                                    GLint xoffset,
                                    GLint yoffset,
                                    GLsizei width,
                                    GLsizei height,
                                    GLenum format,
                                    GLenum type,
                                    const void * pixels)
{
#ifndef NOGGIT_DO_NOT_CHECK_FOR_OPENGL_ERRORS
  verify_context_and_check_for_gl_errors const _ (_current_context, NOGGIT_CURRENT_FUNCTION);
#endif
  return _current_context->functions()->glTexSubImage2D(target, level, xoffset, yoffset, width, height, format, type, pixels);
}
void OpenGL::context::compressedTexSubImage2D(
    GLenum target,
    GLint level,
    GLint xoffset,
    GLint yoffset,
    GLsizei width,
    GLsizei height,
    GLenum format,
    GLsizei imageSize,
    const void * data)
{
#ifndef NOGGIT_DO_NOT_CHECK_FOR_OPENGL_ERRORS
  verify_context_and_check_for_gl_errors const _ (_current_context, NOGGIT_CURRENT_FUNCTION);
#endif
  return _current_context->functions()->glCompressedTexSubImage2D(target, level, xoffset, yoffset, width, height, format, imageSize, data);
}
void OpenGL::context::texImage3D (GLenum target, GLint level, GLint internal_format, GLsizei width, GLsizei height, GLsizei depth, GLint border, GLenum format, GLenum type, GLvoid const* data)
{
#ifndef NOGGIT_DO_NOT_CHECK_FOR_OPENGL_ERRORS
  verify_context_and_check_for_gl_errors const _ (_current_context, NOGGIT_CURRENT_FUNCTION);
#endif
  return _4_1_core_func->glTexImage3D (target, level, internal_format, width, height, depth, border, format, type, data);
}
void OpenGL::context::texSubImage3D (GLenum target,
                                    GLint level,
                                    GLint xoffset,
                                    GLint yoffset,
                                    GLint zoffset,
                                    GLsizei width,
                                    GLsizei height,
                                    GLsizei depth,
                                    GLenum format,
                                    GLenum type,
                                    const void * pixels)
{
#ifndef NOGGIT_DO_NOT_CHECK_FOR_OPENGL_ERRORS
  verify_context_and_check_for_gl_errors const _ (_current_context, NOGGIT_CURRENT_FUNCTION);
#endif
  return _4_1_core_func->glTexSubImage3D (target, level, xoffset,yoffset ,zoffset, width, height, depth, format, type, pixels);
}
void OpenGL::context::compressedTexSubImage3D (GLenum target,
                                                  GLint level,
                                                  GLint xoffset,
                                                  GLint yoffset,
                                                  GLint zoffset,
                                                  GLsizei width,
                                                  GLsizei height,
                                                  GLsizei depth,
                                                  GLenum format,
                                                  GLsizei imageSize,
                                                  const void * data)
{
#ifndef NOGGIT_DO_NOT_CHECK_FOR_OPENGL_ERRORS
  verify_context_and_check_for_gl_errors const _ (_current_context, NOGGIT_CURRENT_FUNCTION);
#endif
  return _4_1_core_func->glCompressedTexSubImage3D (target, level, xoffset,yoffset ,zoffset, width, height, depth, format, imageSize, data);
}
void OpenGL::context::compressedTexImage2D (GLenum target, GLint level, GLenum internalformat, GLsizei width, GLsizei height, GLint border, GLsizei imageSize, GLvoid const* data)
{
#ifndef NOGGIT_DO_NOT_CHECK_FOR_OPENGL_ERRORS
  verify_context_and_check_for_gl_errors const _ (_current_context, NOGGIT_CURRENT_FUNCTION);
#endif
  return _current_context->functions()->glCompressedTexImage2D (target, level, internalformat, width, height, border, imageSize, data);
}
void OpenGL::context::compressedTexImage3D (GLenum target, GLint level, GLenum internalformat, GLsizei width, GLsizei height, GLsizei depth, GLint border, GLsizei imageSize, GLvoid const* data)
{
#ifndef NOGGIT_DO_NOT_CHECK_FOR_OPENGL_ERRORS
  verify_context_and_check_for_gl_errors const _ (_current_context, NOGGIT_CURRENT_FUNCTION);
#endif
  return _4_1_core_func->glCompressedTexImage3D (target, level, internalformat, width, height, depth, border, imageSize, data);
}
void OpenGL::context::generateMipmap (GLenum target)
{
#ifndef NOGGIT_DO_NOT_CHECK_FOR_OPENGL_ERRORS
  verify_context_and_check_for_gl_errors const _ (_current_context, NOGGIT_CURRENT_FUNCTION);
#endif
  return _current_context->functions()->glGenerateMipmap (target);
}
void OpenGL::context::activeTexture (GLenum target)
{
#ifndef NOGGIT_DO_NOT_CHECK_FOR_OPENGL_ERRORS
  verify_context_and_check_for_gl_errors const _ (_current_context, NOGGIT_CURRENT_FUNCTION);
#endif
  return _current_context->functions()->glActiveTexture (target);
}

void OpenGL::context::texParameteri (GLenum target, GLenum pname, GLint param)
{
#ifndef NOGGIT_DO_NOT_CHECK_FOR_OPENGL_ERRORS
  verify_context_and_check_for_gl_errors const _ (_current_context, NOGGIT_CURRENT_FUNCTION);
#endif
  return _current_context->functions()->glTexParameteri (target, pname, param);
}
void OpenGL::context::texParameterf (GLenum target, GLenum pname, GLfloat param)
{
#ifndef NOGGIT_DO_NOT_CHECK_FOR_OPENGL_ERRORS
  verify_context_and_check_for_gl_errors const _ (_current_context, NOGGIT_CURRENT_FUNCTION);
#endif
  return _current_context->functions()->glTexParameterf (target, pname, param);
}
void OpenGL::context::texParameteriv (GLenum target, GLenum pname, GLint const* params)
{
#ifndef NOGGIT_DO_NOT_CHECK_FOR_OPENGL_ERRORS
  verify_context_and_check_for_gl_errors const _ (_current_context, NOGGIT_CURRENT_FUNCTION);
#endif
  return _current_context->functions()->glTexParameteriv (target, pname, params);
}
void OpenGL::context::texParameterfv (GLenum target, GLenum pname, GLfloat const* params)
{
#ifndef NOGGIT_DO_NOT_CHECK_FOR_OPENGL_ERRORS
  verify_context_and_check_for_gl_errors const _ (_current_context, NOGGIT_CURRENT_FUNCTION);
#endif
  return _current_context->functions()->glTexParameterfv (target, pname, params);
}

void OpenGL::context::genVertexArrays (GLuint count, GLuint* arrays)
{
#ifndef NOGGIT_DO_NOT_CHECK_FOR_OPENGL_ERRORS
  verify_context_and_check_for_gl_errors const _ (_current_context, NOGGIT_CURRENT_FUNCTION);
#endif
  return _4_1_core_func->glGenVertexArrays(count, arrays);
}
void OpenGL::context::deleteVertexArray (GLuint count, GLuint* arrays)
{
#ifndef NOGGIT_DO_NOT_CHECK_FOR_OPENGL_ERRORS
  verify_context_and_check_for_gl_errors const _ (_current_context, NOGGIT_CURRENT_FUNCTION);
#endif
  return _4_1_core_func->glDeleteVertexArrays(count, arrays);
}
void OpenGL::context::bindVertexArray (GLenum array)
{
#ifndef NOGGIT_DO_NOT_CHECK_FOR_OPENGL_ERRORS
  verify_context_and_check_for_gl_errors const _ (_current_context, NOGGIT_CURRENT_FUNCTION);
#endif
  return _4_1_core_func->glBindVertexArray(array);
}
void OpenGL::context::genBuffers (GLuint count, GLuint* buffers)
{
#ifndef NOGGIT_DO_NOT_CHECK_FOR_OPENGL_ERRORS
  verify_context_and_check_for_gl_errors const _ (_current_context, NOGGIT_CURRENT_FUNCTION);
#endif
  return _current_context->functions()->glGenBuffers (count, buffers);
}
void OpenGL::context::deleteBuffers (GLuint count, GLuint* buffers)
{
#ifndef NOGGIT_DO_NOT_CHECK_FOR_OPENGL_ERRORS
  verify_context_and_check_for_gl_errors const _ (_current_context, NOGGIT_CURRENT_FUNCTION);
#endif
  return _current_context->functions()->glDeleteBuffers (count, buffers);
}
void OpenGL::context::bindBuffer (GLenum target, GLuint buffer)
{
#ifndef NOGGIT_DO_NOT_CHECK_FOR_OPENGL_ERRORS
  verify_context_and_check_for_gl_errors const _(
      _current_context,
      NOGGIT_CURRENT_FUNCTION,
      [target, buffer]()
      {
        return " target=" + std::string(gl_buffer_target_name(target))
          + " target_enum=" + std::to_string(static_cast<unsigned>(target))
          + " buffer=" + std::to_string(buffer);
      });
#endif
  return _current_context->functions()->glBindBuffer (target, buffer);
}
void OpenGL::context::bindBufferRange (GLenum target, GLuint index, GLuint buffer, GLintptr offset, GLsizeiptr size)
{
#ifndef NOGGIT_DO_NOT_CHECK_FOR_OPENGL_ERRORS
  verify_context_and_check_for_gl_errors const _ (_current_context, NOGGIT_CURRENT_FUNCTION);
#endif
  return _4_1_core_func->glBindBufferRange (target, index, buffer, offset, size);
}
GLvoid* OpenGL::context::mapBuffer (GLenum target, GLenum access)
{
#ifndef NOGGIT_DO_NOT_CHECK_FOR_OPENGL_ERRORS
  verify_context_and_check_for_gl_errors const _ (_current_context, NOGGIT_CURRENT_FUNCTION);
#endif
  return _4_1_core_func->glMapBuffer (target, access);
}
GLboolean OpenGL::context::unmapBuffer (GLenum target)
{
#ifndef NOGGIT_DO_NOT_CHECK_FOR_OPENGL_ERRORS
  verify_context_and_check_for_gl_errors const _ (_current_context, NOGGIT_CURRENT_FUNCTION);
#endif
  return _4_1_core_func->glUnmapBuffer (target);
}
void OpenGL::context::drawElements (GLenum mode, GLsizei count, GLenum type, GLvoid const* indices)
{
#ifndef NOGGIT_DO_NOT_CHECK_FOR_OPENGL_ERRORS
  verify_context_and_check_for_gl_errors const _ (_current_context, NOGGIT_CURRENT_FUNCTION);
#endif
  return _current_context->functions()->glDrawElements (mode, count, type, indices);
}
void OpenGL::context::drawElementsInstanced (GLenum mode, GLsizei count, GLenum type, GLvoid const* indices, GLsizei instancecount)
{
#ifndef NOGGIT_DO_NOT_CHECK_FOR_OPENGL_ERRORS
  verify_context_and_check_for_gl_errors const _ (_current_context, NOGGIT_CURRENT_FUNCTION);
#endif
  return _4_1_core_func->glDrawElementsInstanced (mode, count, type, indices, instancecount);
}
void OpenGL::context::drawRangeElements (GLenum mode, GLuint start, GLuint end, GLsizei count, GLenum type, GLvoid const* indices)
{
#ifndef NOGGIT_DO_NOT_CHECK_FOR_OPENGL_ERRORS
  verify_context_and_check_for_gl_errors const _ (_current_context, NOGGIT_CURRENT_FUNCTION);
#endif
  return _4_1_core_func->glDrawRangeElements (mode, start, end, count, type, indices);
}

void OpenGL::context::genPrograms (GLsizei count, GLuint* programs)
{
  verify_context_and_check_for_gl_errors const _ (_current_context, NOGGIT_CURRENT_FUNCTION);
  return _.extension_functions<QOpenGLExtension_ARB_vertex_program>()->glGenProgramsARB (count, programs);
}
void OpenGL::context::deletePrograms (GLsizei count, GLuint* programs)
{
  verify_context_and_check_for_gl_errors const _ (_current_context, NOGGIT_CURRENT_FUNCTION);
  return _.extension_functions<QOpenGLExtension_ARB_vertex_program>()->glDeleteProgramsARB (count, programs);
}
void OpenGL::context::bindProgram (GLenum target, GLuint program)
{
  verify_context_and_check_for_gl_errors const _ (_current_context, NOGGIT_CURRENT_FUNCTION);
  return _.extension_functions<QOpenGLExtension_ARB_vertex_program>()->glBindProgramARB (target, program);
}
void OpenGL::context::programString (GLenum target, GLenum format, GLsizei len, GLvoid const* pointer)
{
  verify_context_and_check_for_gl_errors const _
    ( _current_context
      , NOGGIT_CURRENT_FUNCTION
      , [this]
      {
        GLint error_position;
        getIntegerv (GL_PROGRAM_ERROR_POSITION_ARB, &error_position);
        return " at " + std::to_string (error_position) + ": " + reinterpret_cast<char const*> (getString (GL_PROGRAM_ERROR_STRING_ARB));
      }
    );
  return _.extension_functions<QOpenGLExtension_ARB_vertex_program>()->glProgramStringARB (target, format, len, pointer);
}
void OpenGL::context::getProgramiv (GLuint program, GLenum pname, GLint* params)
{
#ifndef NOGGIT_DO_NOT_CHECK_FOR_OPENGL_ERRORS
  verify_context_and_check_for_gl_errors const _ (_current_context, NOGGIT_CURRENT_FUNCTION);
#endif
  return _current_context->functions()->glGetProgramiv (program, pname, params);
}
void OpenGL::context::programLocalParameter4f (GLenum target, GLuint index, GLfloat x, GLfloat y, GLfloat z, GLfloat w)
{
  verify_context_and_check_for_gl_errors const _ (_current_context, NOGGIT_CURRENT_FUNCTION);
  return _.extension_functions<QOpenGLExtension_ARB_vertex_program>()->glProgramLocalParameter4fARB (target, index, x, y, z, w);
}

void OpenGL::context::getBooleanv (GLenum target, GLboolean* value)
{
#ifndef NOGGIT_DO_NOT_CHECK_FOR_OPENGL_ERRORS
  verify_context_and_check_for_gl_errors const _ (_current_context, NOGGIT_CURRENT_FUNCTION);
#endif
  return _current_context->functions()->glGetBooleanv (target, value);
}
void OpenGL::context::getDoublev (GLenum target, GLdouble* value)
{
#ifndef NOGGIT_DO_NOT_CHECK_FOR_OPENGL_ERRORS
  verify_context_and_check_for_gl_errors const _ (_current_context, NOGGIT_CURRENT_FUNCTION);
#endif
  return _4_1_core_func->glGetDoublev (target, value);
}
void OpenGL::context::getFloatv (GLenum target, GLfloat* value)
{
#ifndef NOGGIT_DO_NOT_CHECK_FOR_OPENGL_ERRORS
  verify_context_and_check_for_gl_errors const _ (_current_context, NOGGIT_CURRENT_FUNCTION);
#endif
  return _current_context->functions()->glGetFloatv (target, value);
}
void OpenGL::context::getIntegerv (GLenum target, GLint* value)
{
#ifndef NOGGIT_DO_NOT_CHECK_FOR_OPENGL_ERRORS
  verify_context_and_check_for_gl_errors const _ (_current_context, NOGGIT_CURRENT_FUNCTION);
#endif
  return _current_context->functions()->glGetIntegerv (target, value);
}

GLubyte const* OpenGL::context::getString (GLenum target)
{
#ifndef NOGGIT_DO_NOT_CHECK_FOR_OPENGL_ERRORS
  verify_context_and_check_for_gl_errors const _ (_current_context, NOGGIT_CURRENT_FUNCTION);
#endif
  return _current_context->functions()->glGetString (target);
}

GLuint OpenGL::context::createShader (GLenum shader_type)
{
#ifndef NOGGIT_DO_NOT_CHECK_FOR_OPENGL_ERRORS
  verify_context_and_check_for_gl_errors const _ (_current_context, NOGGIT_CURRENT_FUNCTION);
#endif
  return _current_context->functions()->glCreateShader (shader_type);
}
void OpenGL::context::deleteShader (GLuint shader)
{
#ifndef NOGGIT_DO_NOT_CHECK_FOR_OPENGL_ERRORS
  verify_context_and_check_for_gl_errors const _ (_current_context, NOGGIT_CURRENT_FUNCTION);
#endif
  return _current_context->functions()->glDeleteShader (shader);
}
void OpenGL::context::shaderSource (GLuint shader, GLsizei count, GLchar const** string, GLint const* length)
{
#ifndef NOGGIT_DO_NOT_CHECK_FOR_OPENGL_ERRORS
  verify_context_and_check_for_gl_errors const _ (_current_context, NOGGIT_CURRENT_FUNCTION);
#endif
  return _current_context->functions()->glShaderSource (shader, count, string, length);
}
void OpenGL::context::compile_shader (GLuint shader)
{
  {
#ifndef NOGGIT_DO_NOT_CHECK_FOR_OPENGL_ERRORS
    verify_context_and_check_for_gl_errors const _ (_current_context, NOGGIT_CURRENT_FUNCTION);
#endif
    _current_context->functions()->glCompileShader (shader);
  }
  if (get_shader (shader, GL_COMPILE_STATUS) != GL_TRUE)
  {
    std::vector<char> log (get_shader (shader, GL_INFO_LOG_LENGTH));
    _current_context->functions()->glGetShaderInfoLog (shader, static_cast<GLsizei>(log.size()), nullptr, log.data());
    LogError << "glCompileShader failed:\n" << std::string (log.data ()) << std::endl;
    throw std::runtime_error ("compiling shader failed: " + std::string (log.data()));
  }
}
GLint OpenGL::context::get_shader (GLuint shader, GLenum pname)
{
#ifndef NOGGIT_DO_NOT_CHECK_FOR_OPENGL_ERRORS
  verify_context_and_check_for_gl_errors const _ (_current_context, NOGGIT_CURRENT_FUNCTION);
#endif
  GLint params;
  _current_context->functions()->glGetShaderiv (shader, pname, &params);
  return params;
}

GLuint OpenGL::context::createProgram()
{
#ifndef NOGGIT_DO_NOT_CHECK_FOR_OPENGL_ERRORS
  verify_context_and_check_for_gl_errors const _ (_current_context, NOGGIT_CURRENT_FUNCTION);
#endif
  return _current_context->functions()->glCreateProgram();
}
void OpenGL::context::deleteProgram (GLuint program)
{
#ifndef NOGGIT_DO_NOT_CHECK_FOR_OPENGL_ERRORS
  verify_context_and_check_for_gl_errors const _ (_current_context, NOGGIT_CURRENT_FUNCTION);
#endif
  return _current_context->functions()->glDeleteProgram (program);
}
void OpenGL::context::attachShader (GLuint program, GLuint shader)
{
#ifndef NOGGIT_DO_NOT_CHECK_FOR_OPENGL_ERRORS
  verify_context_and_check_for_gl_errors const _ (_current_context, NOGGIT_CURRENT_FUNCTION);
#endif
  return _current_context->functions()->glAttachShader (program, shader);
}
void OpenGL::context::detachShader (GLuint program, GLuint shader)
{
#ifndef NOGGIT_DO_NOT_CHECK_FOR_OPENGL_ERRORS
  verify_context_and_check_for_gl_errors const _ (_current_context, NOGGIT_CURRENT_FUNCTION);
#endif
  return _current_context->functions()->glDetachShader (program, shader);
}
void OpenGL::context::link_program (GLuint program)
{
  {
#ifndef NOGGIT_DO_NOT_CHECK_FOR_OPENGL_ERRORS
    verify_context_and_check_for_gl_errors const _ (_current_context, NOGGIT_CURRENT_FUNCTION);
#endif
    _current_context->functions()->glLinkProgram (program);
  }
  if (get_program (program, GL_LINK_STATUS) != GL_TRUE)
  {
    std::string error = get_program_info_log(program);
    LogError << "linking program failed: " << error << std::endl;
    throw std::runtime_error ("linking program failed: " + error);
  }
}
void OpenGL::context::useProgram (GLuint program)
{
#ifndef NOGGIT_DO_NOT_CHECK_FOR_OPENGL_ERRORS
  verify_context_and_check_for_gl_errors const _ (_current_context, NOGGIT_CURRENT_FUNCTION);
#endif
  return _current_context->functions()->glUseProgram (program);
}
void OpenGL::context::validate_program (GLuint program)
{
  // "The issue is that Mac does not allow validating shaders before
  // they are bound to a VBO. So, validating needs to be done after
  // that, not just after compiling the shader program. The doc says
  // that this is the way to be done afaik, but Windows/Linux does
  // not seem to care."
  if (QSysInfo::productType() == "osx")
  {
    return;
  }

  {
#ifndef NOGGIT_DO_NOT_CHECK_FOR_OPENGL_ERRORS
    verify_context_and_check_for_gl_errors const _ (_current_context, NOGGIT_CURRENT_FUNCTION);
#endif
    _current_context->functions()->glValidateProgram (program);
  }
  if (get_program (program, GL_VALIDATE_STATUS) != GL_TRUE)
  {
    std::string error = get_program_info_log(program);
    LogError << "validating program failed: " << error << std::endl;
    throw std::runtime_error("validating program failed: " + error);
  }
}
GLint OpenGL::context::get_program (GLuint program, GLenum pname)
{
#ifndef NOGGIT_DO_NOT_CHECK_FOR_OPENGL_ERRORS
  verify_context_and_check_for_gl_errors const _ (_current_context, NOGGIT_CURRENT_FUNCTION);
#endif
  GLint params;
  _current_context->functions()->glGetProgramiv (program, pname, &params);
  return params;
}
std::string OpenGL::context::get_program_info_log(GLuint program)
{
  verify_context_and_check_for_gl_errors const _(_current_context, NOGGIT_CURRENT_FUNCTION);
  std::vector<char> log(get_program(program, GL_INFO_LOG_LENGTH));

  if (log.empty())
  {
    return "<empty log>";
  }

  _current_context->functions()->glGetProgramInfoLog(program, static_cast<GLsizei>(log.size()), nullptr, log.data());

  return std::string(log.data());
}

GLint OpenGL::context::getAttribLocation (GLuint program, GLchar const* name)
{
#ifndef NOGGIT_DO_NOT_CHECK_FOR_OPENGL_ERRORS
  verify_context_and_check_for_gl_errors const _ (_current_context, NOGGIT_CURRENT_FUNCTION);
#endif
  return _current_context->functions()->glGetAttribLocation (program, name);
}
void OpenGL::context::vertexAttribPointer (GLuint index, GLint size, GLenum type, GLboolean normalized, GLsizei stride, GLvoid const* pointer)
{
#ifndef NOGGIT_DO_NOT_CHECK_FOR_OPENGL_ERRORS
  verify_context_and_check_for_gl_errors const _ (_current_context, NOGGIT_CURRENT_FUNCTION);
#endif
  return _current_context->functions()->glVertexAttribPointer (index, size, type, normalized, stride, pointer);
}
void OpenGL::context::vertexAttribIPointer (GLuint index,
                                            GLint size,
                                            GLenum type,
                                            GLsizei stride,
                                            const void* pointer)
{
#ifndef NOGGIT_DO_NOT_CHECK_FOR_OPENGL_ERRORS
  verify_context_and_check_for_gl_errors const _ (_current_context, NOGGIT_CURRENT_FUNCTION);
#endif
  return _4_1_core_func->glVertexAttribIPointer (index, size, type, stride, pointer);
}
void OpenGL::context::vertexAttribDivisor (GLuint index, GLuint divisor)
{
#ifndef NOGGIT_DO_NOT_CHECK_FOR_OPENGL_ERRORS
  verify_context_and_check_for_gl_errors const _ (_current_context, NOGGIT_CURRENT_FUNCTION);
#endif
  return _4_1_core_func->glVertexAttribDivisor(index, divisor);
}
void OpenGL::context::enableVertexAttribArray (GLuint index)
{
#ifndef NOGGIT_DO_NOT_CHECK_FOR_OPENGL_ERRORS
  verify_context_and_check_for_gl_errors const _ (_current_context, NOGGIT_CURRENT_FUNCTION);
#endif
  return _current_context->functions()->glEnableVertexAttribArray (index);
}
void OpenGL::context::disableVertexAttribArray (GLuint index)
{
#ifndef NOGGIT_DO_NOT_CHECK_FOR_OPENGL_ERRORS
  verify_context_and_check_for_gl_errors const _ (_current_context, NOGGIT_CURRENT_FUNCTION);
#endif
  return _current_context->functions()->glDisableVertexAttribArray (index);
}

GLint OpenGL::context::getUniformLocation (GLuint program, GLchar const* name)
{
#ifndef NOGGIT_DO_NOT_CHECK_FOR_OPENGL_ERRORS
  verify_context_and_check_for_gl_errors const _ (_current_context, NOGGIT_CURRENT_FUNCTION);
#endif
  return (_current_context->functions()->glGetUniformLocation (program, name));
}

GLint OpenGL::context::getUniformBlockIndex (GLuint program, GLchar const* name)
{
#ifndef NOGGIT_DO_NOT_CHECK_FOR_OPENGL_ERRORS
  verify_context_and_check_for_gl_errors const _ (_current_context, NOGGIT_CURRENT_FUNCTION);
#endif

  auto val (_4_1_core_func->glGetUniformBlockIndex(program, name));
  if (val == -1)
  {
    throw std::logic_error ("unknown uniform block " + std::string (name));
  }
  return val;
}

void OpenGL::context::uniformBlockBinding (GLuint program, GLuint uniformBlockIndex, GLuint uniformBlockBinding)
{
#ifndef NOGGIT_DO_NOT_CHECK_FOR_OPENGL_ERRORS
  verify_context_and_check_for_gl_errors const _ (_current_context, NOGGIT_CURRENT_FUNCTION);
#endif
  return _4_1_core_func->glUniformBlockBinding(program, uniformBlockIndex, uniformBlockBinding);
}

void OpenGL::context::uniform1i (GLint location, GLint value)
{
#ifndef NOGGIT_DO_NOT_CHECK_FOR_OPENGL_ERRORS
  verify_context_and_check_for_gl_errors const _ (_current_context, NOGGIT_CURRENT_FUNCTION);
#endif
  return _current_context->functions()->glUniform1i (location, value);
}
void OpenGL::context::uniform1f (GLint location, GLfloat value)
{
#ifndef NOGGIT_DO_NOT_CHECK_FOR_OPENGL_ERRORS
  verify_context_and_check_for_gl_errors const _ (_current_context, NOGGIT_CURRENT_FUNCTION);
#endif
  return _current_context->functions()->glUniform1f (location, value);
}

void OpenGL::context::uniform1iv (GLint location, GLsizei count, GLint const* value)
{
  verify_context_and_check_for_gl_errors const _(_current_context, NOGGIT_CURRENT_FUNCTION);
  return _current_context->functions()->glUniform1iv(location, count, value);
}

void OpenGL::context::uniform1fv (GLint location, GLsizei count, GLfloat const* value)
{
#ifndef NOGGIT_DO_NOT_CHECK_FOR_OPENGL_ERRORS
  verify_context_and_check_for_gl_errors const _(_current_context, NOGGIT_CURRENT_FUNCTION);
#endif
  return _current_context->functions()->glUniform1fv(location, count, value);
}

void OpenGL::context::uniform2iv (GLint location, GLsizei count, GLint const* value)
{
  verify_context_and_check_for_gl_errors const _(_current_context, NOGGIT_CURRENT_FUNCTION);
  return _current_context->functions()->glUniform2iv(location, count, value);
}

void OpenGL::context::uniform2fv (GLint location, GLsizei count, GLfloat const* value)
{
#ifndef NOGGIT_DO_NOT_CHECK_FOR_OPENGL_ERRORS
  verify_context_and_check_for_gl_errors const _ (_current_context, NOGGIT_CURRENT_FUNCTION);
#endif
  return _current_context->functions()->glUniform2fv (location, count, value);
}
void OpenGL::context::uniform3fv (GLint location, GLsizei count, GLfloat const* value)
{
#ifndef NOGGIT_DO_NOT_CHECK_FOR_OPENGL_ERRORS
  verify_context_and_check_for_gl_errors const _ (_current_context, NOGGIT_CURRENT_FUNCTION);
#endif
  return _current_context->functions()->glUniform3fv (location, count, value);
}
void OpenGL::context::uniform4fv (GLint location, GLsizei count, GLfloat const* value)
{
#ifndef NOGGIT_DO_NOT_CHECK_FOR_OPENGL_ERRORS
  verify_context_and_check_for_gl_errors const _ (_current_context, NOGGIT_CURRENT_FUNCTION);
#endif
  return _current_context->functions()->glUniform4fv (location, count, value);
}
void OpenGL::context::uniformMatrix4fv (GLint location, GLsizei count, GLboolean transpose, GLfloat const* value)
{
#ifndef NOGGIT_DO_NOT_CHECK_FOR_OPENGL_ERRORS
  verify_context_and_check_for_gl_errors const _ (_current_context, NOGGIT_CURRENT_FUNCTION);
#endif
  return _current_context->functions()->glUniformMatrix4fv (location, count, transpose, value);
}

void OpenGL::context::clearStencil (GLint s)
{
#ifndef NOGGIT_DO_NOT_CHECK_FOR_OPENGL_ERRORS
  verify_context_and_check_for_gl_errors const _ (_current_context, NOGGIT_CURRENT_FUNCTION);
#endif
  return _current_context->functions()->glClearStencil (s);
}
void OpenGL::context::stencilFunc (GLenum func, GLint ref, GLuint mask)
{
#ifndef NOGGIT_DO_NOT_CHECK_FOR_OPENGL_ERRORS
  verify_context_and_check_for_gl_errors const _ (_current_context, NOGGIT_CURRENT_FUNCTION);
#endif
  return _current_context->functions()->glStencilFunc (func, ref, mask);
}
void OpenGL::context::stencilOp (GLenum sfail, GLenum dpfail, GLenum dppass)
{
#ifndef NOGGIT_DO_NOT_CHECK_FOR_OPENGL_ERRORS
  verify_context_and_check_for_gl_errors const _ (_current_context, NOGGIT_CURRENT_FUNCTION);
#endif
  return _current_context->functions()->glStencilOp (sfail, dpfail, dppass);
}
void OpenGL::context::colorMask (GLboolean r, GLboolean g, GLboolean b, GLboolean a)
{
#ifndef NOGGIT_DO_NOT_CHECK_FOR_OPENGL_ERRORS
  verify_context_and_check_for_gl_errors const _ (_current_context, NOGGIT_CURRENT_FUNCTION);
#endif
  return _current_context->functions()->glColorMask (r, g, b, a);
}

void OpenGL::context::polygonOffset (GLfloat factor, GLfloat units)
{
#ifndef NOGGIT_DO_NOT_CHECK_FOR_OPENGL_ERRORS
  verify_context_and_check_for_gl_errors const _ (_current_context, NOGGIT_CURRENT_FUNCTION);
#endif
  return _current_context->functions()->glPolygonOffset (factor, units);
}

void OpenGL::context::genFramebuffers (GLsizei n, GLuint *ids)
{
#ifndef NOGGIT_DO_NOT_CHECK_FOR_OPENGL_ERRORS
  verify_context_and_check_for_gl_errors const _ (_current_context, NOGGIT_CURRENT_FUNCTION);
#endif
  return _current_context->functions()->glGenFramebuffers (n, ids);
}
void OpenGL::context::deleteFramebuffers (GLsizei n, GLuint *ids)
{
#ifndef NOGGIT_DO_NOT_CHECK_FOR_OPENGL_ERRORS
  verify_context_and_check_for_gl_errors const _ (_current_context, NOGGIT_CURRENT_FUNCTION);
#endif
  return _current_context->functions()->glDeleteFramebuffers (n, ids);
}
void OpenGL::context::bindFramebuffer (GLenum target, GLuint framebuffer)
{
#ifndef NOGGIT_DO_NOT_CHECK_FOR_OPENGL_ERRORS
  verify_context_and_check_for_gl_errors const _ (_current_context, NOGGIT_CURRENT_FUNCTION);
#endif
  return _current_context->functions()->glBindFramebuffer (target, framebuffer);
}
void OpenGL::context::framebufferTexture2D (GLenum target, GLenum attachment, GLenum textarget, GLuint texture, GLint level)
{
#ifndef NOGGIT_DO_NOT_CHECK_FOR_OPENGL_ERRORS
  verify_context_and_check_for_gl_errors const _ (_current_context, NOGGIT_CURRENT_FUNCTION);
#endif
  return _current_context->functions()->glFramebufferTexture2D (target, attachment, textarget, texture, level);
}
void OpenGL::context::blitFramebuffer (GLint srcX0, GLint srcY0, GLint srcX1, GLint srcY1,
                                       GLint dstX0, GLint dstY0, GLint dstX1, GLint dstY1,
                                       GLbitfield mask, GLenum filter)
{
#ifndef NOGGIT_DO_NOT_CHECK_FOR_OPENGL_ERRORS
  verify_context_and_check_for_gl_errors const _ (_current_context, NOGGIT_CURRENT_FUNCTION);
#endif
  return _4_1_core_func->glBlitFramebuffer (srcX0, srcY0, srcX1, srcY1,
                                            dstX0, dstY0, dstX1, dstY1, mask, filter);
}
void OpenGL::context::drawBuffer (GLenum buf)
{
#ifndef NOGGIT_DO_NOT_CHECK_FOR_OPENGL_ERRORS
  verify_context_and_check_for_gl_errors const _ (_current_context, NOGGIT_CURRENT_FUNCTION);
#endif
  return _4_1_core_func->glDrawBuffer (buf);
}

void OpenGL::context::genRenderbuffers (GLsizei n, GLuint *ids)
{
#ifndef NOGGIT_DO_NOT_CHECK_FOR_OPENGL_ERRORS
  verify_context_and_check_for_gl_errors const _ (_current_context, NOGGIT_CURRENT_FUNCTION);
#endif
  return _current_context->functions()->glGenRenderbuffers (n, ids);
}
void OpenGL::context::bindRenderbuffer (GLenum target, GLuint renderbuffer)
{
#ifndef NOGGIT_DO_NOT_CHECK_FOR_OPENGL_ERRORS
  verify_context_and_check_for_gl_errors const _ (_current_context, NOGGIT_CURRENT_FUNCTION);
#endif
  return _current_context->functions()->glBindRenderbuffer (target, renderbuffer);
}
void OpenGL::context::renderbufferStorage (GLenum target, GLenum internalformat, GLsizei width, GLsizei height)
{
#ifndef NOGGIT_DO_NOT_CHECK_FOR_OPENGL_ERRORS
  verify_context_and_check_for_gl_errors const _ (_current_context, NOGGIT_CURRENT_FUNCTION);
#endif
  return _current_context->functions()->glRenderbufferStorage (target, internalformat, width, height);
}
void OpenGL::context::framebufferRenderbuffer (GLenum target, GLenum attachment, GLenum renderbuffertarget, GLuint renderbuffer)
{
#ifndef NOGGIT_DO_NOT_CHECK_FOR_OPENGL_ERRORS
  verify_context_and_check_for_gl_errors const _ (_current_context, NOGGIT_CURRENT_FUNCTION);
#endif
  return _current_context->functions()->glFramebufferRenderbuffer (target, attachment, renderbuffertarget, renderbuffer);
}

void OpenGL::context::texBuffer(GLenum target, GLenum internalformat, GLuint buffer)
{
#ifndef NOGGIT_DO_NOT_CHECK_FOR_OPENGL_ERRORS
  verify_context_and_check_for_gl_errors const _ (_current_context, NOGGIT_CURRENT_FUNCTION);
#endif
  return _4_1_core_func->glTexBuffer(target, internalformat, buffer);
}

template<GLenum target>
void OpenGL::context::bufferData (GLuint buffer, GLsizeiptr size, GLvoid const* data, GLenum usage)
{
  buffer_data_request_scope const _req_scope(target, buffer);
  GLuint old = 0;

  // Must stay outside the error-check guard: restoring the previous binding is
  // required behaviour, not diagnostics. Skipping it would unbind whatever the
  // caller had bound (including a VAO's element buffer).
  gl.getIntegerv ( target == GL_ARRAY_BUFFER ? GL_ARRAY_BUFFER_BINDING
  : target == GL_DRAW_INDIRECT_BUFFER ? GL_DRAW_INDIRECT_BUFFER_BINDING
  : target == GL_ELEMENT_ARRAY_BUFFER ? GL_ELEMENT_ARRAY_BUFFER_BINDING
  : target == GL_PIXEL_PACK_BUFFER ? GL_PIXEL_PACK_BUFFER_BINDING
  : target == GL_PIXEL_UNPACK_BUFFER ? GL_PIXEL_UNPACK_BUFFER_BINDING
  : target == GL_TRANSFORM_FEEDBACK_BUFFER ? GL_TRANSFORM_FEEDBACK_BUFFER_BINDING
  : target == GL_UNIFORM_BUFFER ? GL_UNIFORM_BUFFER_BINDING
  : throw std::logic_error ("bad bind target")
    , reinterpret_cast<GLint*> (&old)
  );

  gl.bindBuffer (target, buffer);
  bufferData (target, size, data, usage);
  gl.bindBuffer (target, old);
}
template void OpenGL::context::bufferData<GL_ARRAY_BUFFER> (GLuint buffer, GLsizeiptr size, GLvoid const* data, GLenum usage);
template void OpenGL::context::bufferData<GL_PIXEL_PACK_BUFFER> (GLuint buffer, GLsizeiptr size, GLvoid const* data, GLenum usage);
template void OpenGL::context::bufferData<GL_ELEMENT_ARRAY_BUFFER> (GLuint buffer, GLsizeiptr size, GLvoid const* data, GLenum usage);

template<GLenum target, typename T>
void OpenGL::context::bufferData(GLuint buffer, std::vector<T> const& data, GLenum usage)
{
  buffer_data_request_scope const _req_scope(target, buffer);

  GLuint old = 0;
  gl.getIntegerv ( target == GL_ARRAY_BUFFER ? GL_ARRAY_BUFFER_BINDING
  : target == GL_DRAW_INDIRECT_BUFFER ? GL_DRAW_INDIRECT_BUFFER_BINDING
  : target == GL_ELEMENT_ARRAY_BUFFER ? GL_ELEMENT_ARRAY_BUFFER_BINDING
  : target == GL_PIXEL_PACK_BUFFER ? GL_PIXEL_PACK_BUFFER_BINDING
  : target == GL_PIXEL_UNPACK_BUFFER ? GL_PIXEL_UNPACK_BUFFER_BINDING
  : target == GL_TRANSFORM_FEEDBACK_BUFFER ? GL_TRANSFORM_FEEDBACK_BUFFER_BINDING
  : target == GL_UNIFORM_BUFFER ? GL_UNIFORM_BUFFER_BINDING
  : throw std::logic_error ("bad bind target")
    , reinterpret_cast<GLint*> (&old)
  );

  gl.bindBuffer(target, buffer);
  bufferData(target, sizeof(T) * data.size(), data.data(), usage);
  gl.bindBuffer(target, old);
}

void OpenGL::context::bufferData (GLenum target, GLsizeiptr size, GLvoid const* data, GLenum usage)
{
#ifndef NOGGIT_DO_NOT_CHECK_FOR_OPENGL_ERRORS
  buffer_data_request const req = tl_last_buffer_data_request;
  GLint bound = -1;
  GLboolean is_buffer = GL_FALSE;
  GLenum const binding_enum = gl_buffer_target_binding_enum(target);
  if (binding_enum != 0)
  {
    gl.getIntegerv(binding_enum, &bound);
    if (bound > 0)
    {
      is_buffer = _current_context->functions()->glIsBuffer(static_cast<GLuint>(bound));
    }
  }

  // If we crash inside the driver (no GL error reported),
  // this breadcrumb often becomes the last line written.
  if ((target == GL_ARRAY_BUFFER || target == GL_ELEMENT_ARRAY_BUFFER) && size > 0 && size <= 64)
  {
    LogDebug
      << "glBufferData(pre) target=" << gl_buffer_target_name(target)
      << " size=" << static_cast<long long>(size)
      << " usage=" << static_cast<unsigned>(usage)
      << " bound=" << bound
      << (req.target == target ? (" req_buffer=" + std::to_string(static_cast<unsigned>(req.buffer))) : "")
      << std::endl;
  }

  verify_context_and_check_for_gl_errors const _(
      _current_context,
      NOGGIT_CURRENT_FUNCTION,
      [target, size, usage, bound, is_buffer, req]()
      {
        return " target=" + std::string(gl_buffer_target_name(target))
          + " target_enum=" + std::to_string(static_cast<unsigned>(target))
          + " size=" + std::to_string(static_cast<long long>(size))
          + " usage=" + std::to_string(static_cast<unsigned>(usage))
          + " bound=" + std::to_string(bound)
          + " isBuffer=" + std::to_string(static_cast<int>(is_buffer))
          + (req.target == target ? (" req_buffer=" + std::to_string(static_cast<unsigned>(req.buffer))) : "");
      });
#endif
  return _current_context->functions()->glBufferData (target, size, data, usage);
}
void OpenGL::context::bufferSubData (GLenum target, GLintptr offset, GLsizeiptr size, GLvoid const* data)
{
#ifndef NOGGIT_DO_NOT_CHECK_FOR_OPENGL_ERRORS
  buffer_data_request const req = tl_last_buffer_data_request;
  GLint bound = -1;
  GLboolean is_buffer = GL_FALSE;
  GLenum const binding_enum = gl_buffer_target_binding_enum(target);
  if (binding_enum != 0)
  {
    gl.getIntegerv(binding_enum, &bound);
    if (bound > 0)
    {
      is_buffer = _current_context->functions()->glIsBuffer(static_cast<GLuint>(bound));
    }
  }

  verify_context_and_check_for_gl_errors const _(
      _current_context,
      NOGGIT_CURRENT_FUNCTION,
      [target, offset, size, bound, is_buffer, req]()
      {
        return " target=" + std::string(gl_buffer_target_name(target))
          + " target_enum=" + std::to_string(static_cast<unsigned>(target))
          + " offset=" + std::to_string(static_cast<long long>(offset))
          + " size=" + std::to_string(static_cast<long long>(size))
          + " bound=" + std::to_string(bound)
          + " isBuffer=" + std::to_string(static_cast<int>(is_buffer))
          + (req.target == target ? (" req_buffer=" + std::to_string(static_cast<unsigned>(req.buffer))) : "");
      });
#endif
  return _current_context->functions()->glBufferSubData (target, offset, size, data);
}

template<GLenum target>
void OpenGL::context::bufferSubData (GLuint buffer, GLintptr offset, GLsizeiptr size, GLvoid const* data)
{
  buffer_data_request_scope const _req_scope(target, buffer);

  GLuint old = 0;
  gl.getIntegerv ( target == GL_ARRAY_BUFFER ? GL_ARRAY_BUFFER_BINDING
  : target == GL_DRAW_INDIRECT_BUFFER ? GL_DRAW_INDIRECT_BUFFER_BINDING
  : target == GL_ELEMENT_ARRAY_BUFFER ? GL_ELEMENT_ARRAY_BUFFER_BINDING
  : target == GL_PIXEL_PACK_BUFFER ? GL_PIXEL_PACK_BUFFER_BINDING
  : target == GL_PIXEL_UNPACK_BUFFER ? GL_PIXEL_UNPACK_BUFFER_BINDING
  : target == GL_TRANSFORM_FEEDBACK_BUFFER ? GL_TRANSFORM_FEEDBACK_BUFFER_BINDING
  : target == GL_UNIFORM_BUFFER ? GL_UNIFORM_BUFFER_BINDING
  : throw std::logic_error ("bad bind target")
    , reinterpret_cast<GLint*> (&old)
  );
  gl.bindBuffer(target, buffer);
  bufferSubData(target, offset, size, data);
  gl.bindBuffer(target, old);
}

template<GLenum target, typename T>
void OpenGL::context::bufferSubData(GLuint buffer, GLintptr offset, std::vector<T> const& data)
{
  buffer_data_request_scope const _req_scope(target, buffer);

  GLuint old = 0;
  gl.getIntegerv ( target == GL_ARRAY_BUFFER ? GL_ARRAY_BUFFER_BINDING
                   : target == GL_DRAW_INDIRECT_BUFFER ? GL_DRAW_INDIRECT_BUFFER_BINDING
                   : target == GL_ELEMENT_ARRAY_BUFFER ? GL_ELEMENT_ARRAY_BUFFER_BINDING
                   : target == GL_PIXEL_PACK_BUFFER ? GL_PIXEL_PACK_BUFFER_BINDING
                   : target == GL_PIXEL_UNPACK_BUFFER ? GL_PIXEL_UNPACK_BUFFER_BINDING
                   : target == GL_TRANSFORM_FEEDBACK_BUFFER ? GL_TRANSFORM_FEEDBACK_BUFFER_BINDING
                   : target == GL_UNIFORM_BUFFER ? GL_UNIFORM_BUFFER_BINDING
                   : throw std::logic_error ("bad bind target")
    , reinterpret_cast<GLint*> (&old)
  );
  gl.bindBuffer(target, buffer);
  bufferSubData(target, offset, sizeof(T) * data.size(), data.data());
  gl.bindBuffer(target, old);
}

template void OpenGL::context::bufferData<GL_ARRAY_BUFFER, float>(GLuint buffer, std::vector<float> const& data, GLenum usage);
template void OpenGL::context::bufferData<GL_ARRAY_BUFFER, glm::vec2>(GLuint buffer, std::vector<glm::vec2> const& data, GLenum usage);
template void OpenGL::context::bufferData<GL_ARRAY_BUFFER, glm::vec3>(GLuint buffer, std::vector<glm::vec3> const& data, GLenum usage);
template void OpenGL::context::bufferData<GL_ARRAY_BUFFER, glm::vec4>(GLuint buffer, std::vector<glm::vec4> const& data, GLenum usage);
template void OpenGL::context::bufferData<GL_ELEMENT_ARRAY_BUFFER, std::uint8_t>(GLuint buffer, std::vector<std::uint8_t> const& data, GLenum usage);
template void OpenGL::context::bufferData<GL_ELEMENT_ARRAY_BUFFER, std::uint16_t>(GLuint buffer, std::vector<std::uint16_t> const& data, GLenum usage);
template void OpenGL::context::bufferData<GL_ELEMENT_ARRAY_BUFFER, std::uint32_t>(GLuint buffer, std::vector<std::uint32_t> const& data, GLenum usage);

template void OpenGL::context::bufferSubData<GL_ARRAY_BUFFER, float>(GLuint buffer, GLintptr offset, std::vector<float> const& data);
template void OpenGL::context::bufferSubData<GL_ARRAY_BUFFER, glm::vec2>(GLuint buffer, GLintptr offset, std::vector<glm::vec2> const& data);
template void OpenGL::context::bufferSubData<GL_ARRAY_BUFFER, glm::vec3>(GLuint buffer, GLintptr offset, std::vector<glm::vec3> const& data);
template void OpenGL::context::bufferSubData<GL_ARRAY_BUFFER, glm::vec4>(GLuint buffer, GLintptr offset, std::vector<glm::vec4> const& data);
template void OpenGL::context::bufferSubData<GL_ARRAY_BUFFER>(GLuint buffer, GLintptr offset, GLsizeiptr size, GLvoid const* data);


void OpenGL::context::drawElements (GLenum mode, GLuint index_buffer, GLsizei count, GLenum type, GLvoid const* indices)
{
  GLuint old = 0;
  gl.getIntegerv (GL_ELEMENT_ARRAY_BUFFER_BINDING, reinterpret_cast<GLint*>(&old));
  gl.bindBuffer (GL_ELEMENT_ARRAY_BUFFER, index_buffer);
  drawElements (mode, count, type, indices);
  gl.bindBuffer (GL_ELEMENT_ARRAY_BUFFER, old);
}

void OpenGL::context::drawArrays (GLenum mode, GLint first, GLsizei count)
{
#ifndef NOGGIT_DO_NOT_CHECK_FOR_OPENGL_ERRORS
  verify_context_and_check_for_gl_errors const _ (_current_context, NOGGIT_CURRENT_FUNCTION);
#endif
  return _4_1_core_func->glDrawArrays (mode, first, count);
}

void OpenGL::context::drawArraysInstanced(GLenum mode, GLint first, GLsizei count, GLsizei instancecount)
{
#ifndef NOGGIT_DO_NOT_CHECK_FOR_OPENGL_ERRORS
  verify_context_and_check_for_gl_errors const _ (_current_context, NOGGIT_CURRENT_FUNCTION);
#endif

  return _4_1_core_func->glDrawArraysInstanced (mode, first, count, instancecount);
}

void OpenGL::context::genQueries(GLsizei n, GLuint* ids)
{
#ifndef NOGGIT_DO_NOT_CHECK_FOR_OPENGL_ERRORS
  verify_context_and_check_for_gl_errors const _ (_current_context, NOGGIT_CURRENT_FUNCTION);
#endif
  return _4_1_core_func->glGenQueries(n, ids);
}

void OpenGL::context::deleteQueries(GLsizei n, GLuint* ids)
{
#ifndef NOGGIT_DO_NOT_CHECK_FOR_OPENGL_ERRORS
  verify_context_and_check_for_gl_errors const _ (_current_context, NOGGIT_CURRENT_FUNCTION);
#endif
  return _4_1_core_func->glDeleteQueries(n, ids);
}

void OpenGL::context::beginQuery(GLenum target, GLuint id)
{
#ifndef NOGGIT_DO_NOT_CHECK_FOR_OPENGL_ERRORS
  verify_context_and_check_for_gl_errors const _ (_current_context, NOGGIT_CURRENT_FUNCTION);
#endif
  return _4_1_core_func->glBeginQuery(target, id);
}

void OpenGL::context::endQuery(GLenum target)
{
#ifndef NOGGIT_DO_NOT_CHECK_FOR_OPENGL_ERRORS
  verify_context_and_check_for_gl_errors const _ (_current_context, NOGGIT_CURRENT_FUNCTION);
#endif
  return _4_1_core_func->glEndQuery(target);
}

void OpenGL::context::getQueryObjectiv(GLuint id, GLenum pname, GLint* params)
{
#ifndef NOGGIT_DO_NOT_CHECK_FOR_OPENGL_ERRORS
  verify_context_and_check_for_gl_errors const _ (_current_context, NOGGIT_CURRENT_FUNCTION);
#endif
  return _4_1_core_func->glGetQueryObjectiv(id, pname, params);
}

#endif //NOGGIT_CONTEXT_INL
