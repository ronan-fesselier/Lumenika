#pragma once

/**
 * \file Functions_1_2.h
 * \brief Declares the OpenGL 1.2 function wrapper interface.
 */

#include "Functions_1_1.h"

namespace lmnk::gl
{
    /**
     * \class Functions_1_2
     * \brief Exposes the OpenGL 1.2 function set.
     */
    class LUMENIKA_GL_API Functions_1_2 : public Functions_1_1
    {
        bool m_loaded = false;

    public:
        explicit Functions_1_2();
        Functions_1_2(const Functions_1_2&) = delete;
        Functions_1_2& operator=(const Functions_1_2&) = delete;
        Functions_1_2(Functions_1_2&&) = delete;
        Functions_1_2& operator=(Functions_1_2&&) = delete;
        virtual ~Functions_1_2();

    protected:
        bool initialize();

    public:
        /**
         * \brief The glBlendColor function sets the blend color.
         *
         * \param red Specifies the red component of the blend color.
         * \param green Specifies the green component of the blend color.
         * \param blue Specifies the blue component of the blend color.
         * \param alpha Specifies the alpha component of the blend color.
         * \param caller Optional parameter to specify the caller function or context.
         */
        GLvoid glBlendColor(
            GLfloat red, GLfloat green, GLfloat blue, GLfloat alpha, const char* caller = nullptr) const;

        /**
         * \brief The glBlendEquation function sets the blend equation.
         *
         * \param mode Specifies the blend equation.
         * Accepted values are GL_FUNC_ADD, GL_FUNC_SUBTRACT, GL_FUNC_REVERSE_SUBTRACT, GL_MIN, and
         * GL_MAX.
         * \param caller Optional parameter to specify the caller function or context.
         */
        GLvoid glBlendEquation(GLenum mode, const char* caller = nullptr) const;

        /**
         * \brief The glCopyTexSubImage3D function copies a subimage from the frame buffer to a 3D texture.
         *
         * \param target Specifies the target texture.
         * Accepted values are GL_TEXTURE_3D, GL_TEXTURE_2D_ARRAY, and GL_TEXTURE_CUBE_MAP_ARRAY.
         * \param level Specifies the level-of-detail number. Level 0 is the base image level. Level n is the nth
         * mipmap reduction image.
         * \param xoffset Specifies the x offset within the texture array.
         * \param yoffset Specifies the y offset within the texture array.
         * \param zoffset Specifies the z offset within the texture array.
         * \param x Specifies the window x coordinate of the lower-left corner of the rectangular region of
         * pixels to be copied.
         * \param y Specifies the window y coordinate of the lower-left corner of the rectangular region of
         * pixels to be copied.
         * \param width Specifies the width of the texture subimage.
         * \param height Specifies the height of the texture subimage.
         * \param caller Optional parameter to specify the caller function or context.
         */
        GLvoid glCopyTexSubImage3D(
            GLenum target,
            GLint level,
            GLint xoffset,
            GLint yoffset,
            GLint zoffset,
            GLint x,
            GLint y,
            GLsizei width,
            GLsizei height,
            const char* caller = nullptr) const;

        /**
         * \brief The glDrawRangeElements function renders primitives from array data.
         *
         * \param mode Specifies what kind of primitives to render.
         * Accepted values are GL_POINTS, GL_LINE_STRIP, GL_LINE_LOOP, GL_LINES, GL_TRIANGLE_STRIP,
         * GL_TRIANGLE_FAN, and GL_TRIANGLES.
         * \param start Specifies the minimum array index contained in indices.
         * \param end Specifies the maximum array index contained in indices.
         * \param count Specifies the number of elements to be rendered.
         * \param type Specifies the type of the values in indices.
         * Must be one of GL_UNSIGNED_BYTE, GL_UNSIGNED_SHORT, or GL_UNSIGNED_INT.
         * \param indices Specifies a pointer to the location where the indices are stored.
         * \param caller Optional parameter to specify the caller function or context.
         */
        GLvoid glDrawRangeElements(
            GLenum mode,
            GLuint start,
            GLuint end,
            GLsizei count,
            GLenum type,
            const GLvoid* indices,
            const char* caller = nullptr) const;

        /**
         * \brief  The glTexImage3D function specifies a three-dimensional texture image.
         *
         * \param target Specifies the target texture.
         *  Accepted values are GL_TEXTURE_3D, GL_PROXY_TEXTURE_3D, GL_TEXTURE_2D_ARRAY,
         * GL_PROXY_TEXTURE_2D_ARRAY, GL_TEXTURE_CUBE_MAP_ARRAY, and GL_PROXY_TEXTURE_CUBE_MAP_ARRAY.
         * \param level  Specifies the level-of-detail number. Level 0 is the base image level. Level n is
         * the nth mipmap reduction image.
         * \param internalformat Specifies the number of color components in the texture.
         * \param width  Specifies the width of the texture image.
         * \param height Specifies the height of the texture image.
         * \param depth  Specifies the depth of the texture image.
         * \param border Specifies the width of the border.
         *  Must be either 0 or 1.
         * \param format Specifies the format of the pixel data.
         *  Accepted values are GL_RED, GL_RG, GL_RGB, GL_BGR, GL_RGBA, GL_BGRA,
         * GL_DEPTH_COMPONENT, GL_DEPTH_STENCIL, GL_RED_INTEGER, GL_RG_INTEGER, GL_RGB_INTEGER, GL_BGR_INTEGER,
         * GL_RGBA_INTEGER, GL_BGRA_INTEGER, GL_STENCIL_INDEX.
         * \param type  Specifies the data type of the pixel data.
         *  Accepted values are GL_UNSIGNED_BYTE, GL_BYTE, GL_UNSIGNED_SHORT, GL_SHORT,
         * GL_UNSIGNED_INT, GL_INT, GL_HALF_FLOAT, GL_FLOAT, GL_UNSIGNED_BYTE_3_3_2, GL_UNSIGNED_BYTE_2_3_3_REV,
         * GL_UNSIGNED_SHORT_5_6_5, GL_UNSIGNED_SHORT_5_6_5_REV, GL_UNSIGNED_SHORT_4_4_4_4,
         * GL_UNSIGNED_SHORT_4_4_4_4_REV, GL_UNSIGNED_SHORT_5_5_5_1, GL_UNSIGNED_SHORT_1_5_5_5_REV,
         * GL_UNSIGNED_INT_8_8_8_8, GL_UNSIGNED_INT_8_8_8_8_REV, GL_UNSIGNED_INT_10_10_10_2,
         * GL_UNSIGNED_INT_2_10_10_10_REV, GL_UNSIGNED_INT_24_8, GL_UNSIGNED_INT_10F_11F_11F_REV,
         * GL_UNSIGNED_INT_5_9_9_9_REV, GL_FLOAT_32_UNSIGNED_INT_24_8_REV.
         * \param pixels Specifies a pointer to the image data in memory.
         * \param caller Optional parameter to specify the caller function or context.
         */
        GLvoid glTexImage3D(
            GLenum target,
            GLint level,
            GLint internalformat,
            GLsizei width,
            GLsizei height,
            GLsizei depth,
            GLint border,
            GLenum format,
            GLenum type,
            const GLvoid* pixels,
            const char* caller = nullptr) const;

        /**
         * \brief The glTexSubImage3D function specifies a three-dimensional texture subimage.
         *
         * \param target Specifies the target texture.
         * Accepted values are GL_TEXTURE_3D, GL_TEXTURE_2D_ARRAY, and GL_TEXTURE_CUBE_MAP_ARRAY.
         * \param level Specifies the level-of-detail number. Level 0 is the base image level. Level n is the nth
         * mipmap reduction image.
         * \param xoffset Specifies a texel offset in the x direction within the texture array.
         * \param yoffset Specifies a texel offset in the y direction within the texture array.
         * \param zoffset Specifies a texel offset in the z direction within the texture array.
         * \param width Specifies the width of the texture subimage.
         * \param height Specifies the height of the texture subimage.
         * \param depth Specifies the depth of the texture subimage.
         * \param format Specifies the format of the pixel data.
         * Accepted values are GL_RED, GL_RG, GL_RGB, GL_BGR, GL_RGBA, GL_BGRA, GL_DEPTH_COMPONENT,
         * GL_DEPTH_STENCIL, GL_RED_INTEGER, GL_RG_INTEGER, GL_RGB_INTEGER, GL_BGR_INTEGER, GL_RGBA_INTEGER,
         * GL_BGRA_INTEGER, GL_STENCIL_INDEX.
         * \param type Specifies the data type of the pixel data.
         * Accepted values are GL_UNSIGNED_BYTE, GL_BYTE, GL_UNSIGNED_SHORT, GL_SHORT, GL_UNSIGNED_INT,
         * GL_INT, GL_HALF_FLOAT, GL_FLOAT, GL_UNSIGNED_BYTE_3_3_2, GL_UNSIGNED_BYTE_2_3_3_REV, GL_UNSIGNED_SHORT_5_6_5,
         * GL_UNSIGNED_SHORT_5_6_5_REV, GL_UNSIGNED_SHORT_4_4_4_4, GL_UNSIGNED_SHORT_4_4_4_4_REV,
         * GL_UNSIGNED_SHORT_5_5_5_1, GL_UNSIGNED_SHORT_1_5_5_5_REV, GL_UNSIGNED_INT_8_8_8_8,
         * GL_UNSIGNED_INT_8_8_8_8_REV, GL_UNSIGNED_INT_10_10_10_2, GL_UNSIGNED_INT_2_10_10_10_REV,
         * GL_UNSIGNED_INT_24_8, GL_UNSIGNED_INT_10F_11F_11F_REV, GL_UNSIGNED_INT_5_9_9_9_REV,
         * GL_FLOAT_32_UNSIGNED_INT_24_8_REV.
         * \param pixels Specifies a pointer to the image data in memory.
         * \param caller Optional parameter to specify the caller function or context.
         */
        GLvoid glTexSubImage3D(
            GLenum target,
            GLint level,
            GLint xoffset,
            GLint yoffset,
            GLint zoffset,
            GLsizei width,
            GLsizei height,
            GLsizei depth,
            GLenum format,
            GLenum type,
            const GLvoid* pixels,
            const char* caller = nullptr) const;
    };
} // namespace lmnk::gl
