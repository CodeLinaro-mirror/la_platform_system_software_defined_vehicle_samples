// Copyright (C) 2026 The Android Open Source Project
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//     http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.

//! Sample that shows how to generate a texture completely from a
//! memory buffer and render it onscreen.  This helps demonstrate
//! one option for getting any arbitrary 2d image (or video frame)
//! data into a GL surface that can be then displayed onscreen.
//!
//! NOT FOR PRODUCTION USE

#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <GLES2/gl2.h>
#include <GLES2/gl2ext.h>
#include <drm/drm_mode.h>

#include <fcntl.h>
#include <gbm.h>
#include <stdlib.h>
#include <sys/select.h>
#include <xf86drm.h>
#include <xf86drmMode.h>

#include <cerrno>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <memory>
#include <optional>
#include <string>
#include <thread>
#include <vector>

namespace {
/* --- Global State Management --- */

struct DrmState {
    int fd;
    uint32_t conn_id;
    uint32_t crtc_id;
    drmModeModeInfo mode;
};

struct GbmState {
    gbm_device* dev;
};

struct EglState {
    EGLDisplay display;
    EGLContext context;
};

// Represents a single frame in a swapchain.
struct RenderBuffer {
    gbm_bo* bo;
    uint32_t fb_id;
    GLuint tex_id;
    GLuint fbo_id;
    EGLImageKHR image;
};

std::optional<uint32_t> modeset_find_crtc(int fd, drmModeRes& res, drmModeConnector& conn) {
    for (int i = 0; i < conn.count_encoders; ++i) {
        auto enc =
                std::unique_ptr<drmModeEncoder,
                                decltype(&drmModeFreeEncoder)>(drmModeGetEncoder(fd,
                                                                                 conn.encoders[i]),
                                                               drmModeFreeEncoder);
        if (!enc) {
            continue;
        }

        for (int j = 0; j < res.count_crtcs; ++j) {
            // Check if the encoder is compatible with this specific CRTC.
            // 'possible_crtcs' is a bitmask where the bit at index 'j' corresponds
            // to the j-th CRTC in the resources list. If the bit is 0, this encoder
            // cannot drive this CRTC, so we skip it.
            if (!(enc->possible_crtcs & (1 << j))) {
                continue;
            }
            return res.crtcs[j];
        }
    }
    return std::nullopt;
}

/*
 * Creates a RenderBuffer (GBM BO + DRM FB + GL FBO).
 */
RenderBuffer create_render_buffer(const DrmState& drm, const GbmState& gbm, const EglState& egl) {
    RenderBuffer rb = {0};

    // Allocate GBM Buffer
    rb.bo = gbm_bo_create(gbm.dev, drm.mode.hdisplay, drm.mode.vdisplay, GBM_FORMAT_ARGB8888,
                          GBM_BO_USE_SCANOUT | GBM_BO_USE_RENDERING | GBM_BO_USE_LINEAR);

    if (!rb.bo) {
        fprintf(stderr, "Failed to create GBM BO\n");
        exit(1);
    }

    // Create DRM Framebuffer
    const auto width = gbm_bo_get_width(rb.bo);
    const auto height = gbm_bo_get_height(rb.bo);
    const auto format = gbm_bo_get_format(rb.bo);
    const auto handle = gbm_bo_get_handle(rb.bo).u32;
    const auto modifier = gbm_bo_get_modifier(rb.bo);
    const auto plane_fd = gbm_bo_get_fd_for_plane(rb.bo, 0);
    const auto offset = gbm_bo_get_offset(rb.bo, 0);
    const auto stride = gbm_bo_get_stride_for_plane(rb.bo, 0);

    const auto ret = drmModeAddFB(drm.fd, width, height, 24, 32, gbm_bo_get_stride(rb.bo), handle,
                                  &rb.fb_id);
    if (ret) {
        fprintf(stderr, "Failed to create DRM FB: %s\n", strerror(errno));
        exit(1);
    }

    // Create EGL Image from GBM BO
    // This allows OpenGL to render into the buffer we just allocated.
    const EGLint attribs[] = {EGL_WIDTH,
                              static_cast<EGLint>(width),
                              EGL_HEIGHT,
                              static_cast<EGLint>(height),
                              EGL_LINUX_DRM_FOURCC_EXT,
                              static_cast<EGLint>(format),
                              EGL_DMA_BUF_PLANE0_FD_EXT,
                              plane_fd,
                              EGL_DMA_BUF_PLANE0_OFFSET_EXT,
                              static_cast<EGLint>(offset),
                              EGL_DMA_BUF_PLANE0_PITCH_EXT,
                              static_cast<EGLint>(stride),
                              EGL_DMA_BUF_PLANE0_MODIFIER_LO_EXT,
                              static_cast<EGLint>(modifier & 0xFFFFFFFF),
                              EGL_DMA_BUF_PLANE0_MODIFIER_HI_EXT,
                              static_cast<EGLint>((modifier >> 32) & 0xFFFFFFFF),
                              EGL_NONE};

    rb.image = eglCreateImageKHR(egl.display, EGL_NO_CONTEXT, EGL_LINUX_DMA_BUF_EXT, NULL, attribs);
    if (rb.image == EGL_NO_IMAGE_KHR) {
        const auto err = eglGetError();
        fprintf(stderr, "Failed to create EGLImage: %d\n", err);
        exit(1);
    }

    // Bind EGL Image to GL Texture and FBO
    glGenTextures(1, &rb.tex_id);
    glBindTexture(GL_TEXTURE_2D, rb.tex_id);
    glEGLImageTargetTexture2DOES(GL_TEXTURE_2D, rb.image);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);

    glGenFramebuffers(1, &rb.fbo_id);
    glBindFramebuffer(GL_FRAMEBUFFER, rb.fbo_id);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, rb.tex_id, 0);

    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
        fprintf(stderr, "Framebuffer incomplete\n");
        exit(1);
    }

    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    return rb;
}

/* --- Initialization --- */

void init_drm(DrmState& drm, const std::optional<uint32_t>& display_id) {
    drm.fd = open("/dev/dri/card0", O_RDWR | O_CLOEXEC);
    if (drm.fd < 0) {
        fprintf(stderr, "Cannot open /dev/dri/card0\n");
        exit(1);
    }

    const auto resources =
            std::unique_ptr<drmModeRes, decltype(&drmModeFreeResources)>(drmModeGetResources(
                                                                                 drm.fd),
                                                                         drmModeFreeResources);
    if (!resources) {
        fprintf(stderr, "drmModeGetResources failed\n");
        exit(1);
    }

    std::unique_ptr<drmModeConnector, decltype(&drmModeFreeConnector)>
            connector(nullptr, drmModeFreeConnector);
    for (int i = 0; i < resources->count_connectors; i++) {
        connector.reset(drmModeGetConnector(drm.fd, resources->connectors[i]));
        if (connector->connection == DRM_MODE_CONNECTED &&
            (!display_id.has_value() || display_id.value() == connector->connector_type_id)) {
            break;
        }
        connector.reset();
    }
    if (!connector) {
        fprintf(stderr, "Cannot find a valid connector\n");
        exit(1);
    }

    drm.conn_id = connector->connector_id;
    drm.mode = connector->modes[0];

    const auto crtc_id = modeset_find_crtc(drm.fd, *resources, *connector);

    if (!crtc_id.has_value()) {
        fprintf(stderr, "Failed to get crtc_id.");
        exit(1);
    }
    drm.crtc_id = crtc_id.value();

    printf("DRM initialized. Resolution: %dx%d@%d\n", drm.mode.hdisplay, drm.mode.vdisplay,
           drm.mode.vrefresh);
}

void init_gbm_egl(const DrmState& drm, GbmState& gbm, EglState& egl) {
    gbm.dev = gbm_create_device(drm.fd);

    egl.display = eglGetDisplay(EGL_DEFAULT_DISPLAY);
    eglInitialize(egl.display, NULL, NULL);

    EGLint attributes[] = {EGL_SURFACE_TYPE, EGL_DONT_CARE, EGL_RENDERABLE_TYPE, EGL_OPENGL_ES2_BIT,
                           EGL_NONE};
    EGLConfig config;
    EGLint num_config;
    eglChooseConfig(egl.display, attributes, &config, 1, &num_config);
    eglBindAPI(EGL_OPENGL_ES_API);
    egl.context = eglCreateContext(egl.display, config, EGL_NO_CONTEXT,
                                   (EGLint[]){EGL_CONTEXT_CLIENT_VERSION, 2, EGL_NONE});
    if (egl.context == nullptr) {
        fprintf(stderr, "eglCreateContext failed\n");
        exit(1);
    }

    if (!eglMakeCurrent(egl.display, EGL_NO_SURFACE, EGL_NO_SURFACE, egl.context)) {
        fprintf(stderr, "eglMakeCurrent failed\n");
        exit(1);
    }
}

/* --- Shaders --- */
static constexpr char kVertexShaderSrc[] = R"(
attribute vec4 position;
void main() {
    gl_Position = position;
}
)";

static constexpr char kFragmentShaderSrc[] = R"(
precision mediump float;
uniform vec4 color;
void main() {
    gl_FragColor = color;
}
)";

GLuint compile_shader(const char* src, GLenum type) {
    GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &src, NULL);
    glCompileShader(shader);
    return shader;
}

}  // namespace

int main(int argc, char* argv[]) {
    // Parse command line arguments
    std::optional<uint32_t> display_id;
    bool use_double_buffer = false;
    for (int i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "-display_id") == 0 && i + 1 < argc) {
            display_id = static_cast<uint32_t>(atoi(argv[++i]));
            continue;
        }
        if (strcmp(argv[i], "-double_buffer") == 0) {
            use_double_buffer = true;
            continue;
        }
        fprintf(stderr, "Unknown argument: %s\n", argv[i]);
        return 1;
    }

    printf("Display: %s\n", display_id ? std::to_string(*display_id).c_str() : "default");
    printf("Swapchain: %s\n", use_double_buffer ? "double bufer" : "single buffer");

    DrmState drm;
    GbmState gbm;
    EglState egl;

    init_drm(drm, display_id);
    init_gbm_egl(drm, gbm, egl);

    // --- GL Setup ---
    GLuint vs = compile_shader(kVertexShaderSrc, GL_VERTEX_SHADER);
    GLuint fs = compile_shader(kFragmentShaderSrc, GL_FRAGMENT_SHADER);
    GLuint program = glCreateProgram();
    glAttachShader(program, vs);
    glAttachShader(program, fs);
    glLinkProgram(program);
    glUseProgram(program);

    GLfloat vertices[] = {0.0f, 0.5f, 0.0f, -0.5f, -0.5f, 0.0f, 0.5f, -0.5f, 0.0f};
    GLuint vbo;
    glGenBuffers(1, &vbo);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

    GLint posAttrib = glGetAttribLocation(program, "position");
    glEnableVertexAttribArray(posAttrib);
    glVertexAttribPointer(posAttrib, 3, GL_FLOAT, GL_FALSE, 0, 0);
    GLint colorUniform = glGetUniformLocation(program, "color");

    // --- Swapchain Setup ---
    // Create 2 buffers manually
    size_t front_idx = 0;
    std::vector<RenderBuffer> buffers(use_double_buffer ? 2 : 1);
    for (auto& buf : buffers) {
        buf = create_render_buffer(drm, gbm, egl);
    }

    // Initial Modeset
    drmModeSetCrtc(drm.fd, drm.crtc_id, buffers[front_idx].fb_id, 0, 0, &drm.conn_id, 1, &drm.mode);

    uint32_t frame_count = 0;
    const auto target_frame_duration = std::chrono::microseconds(1000000 / drm.mode.vrefresh);
    while (true) {
        const auto start_time = std::chrono::steady_clock::now();
        // Pick back buffer
        const size_t back_idx = use_double_buffer ? (front_idx + 1) % 2 : 0;
        const RenderBuffer& back_buf = buffers[back_idx];

        // Bind FBO (Explicit rendering target)
        glBindFramebuffer(GL_FRAMEBUFFER, back_buf.fbo_id);

        // Draw
        glViewport(0, 0, drm.mode.hdisplay, drm.mode.vdisplay);

        const float r = (frame_count % 100) / 100.0f;
        const float g = ((frame_count + 33) % 100) / 100.0f;
        const float b = ((frame_count + 66) % 100) / 100.0f;
        glUniform4f(colorUniform, r, g, b, 1.0f);

        glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        glDrawArrays(GL_TRIANGLES, 0, 3);

        // glFinish() forces CPU to wait for GPU.
        glFinish();

        // Unbind FBO to allow driver to cleanup internal resources.
        glBindFramebuffer(GL_FRAMEBUFFER, 0);

        if (use_double_buffer) {
            // Queue Page Flip
            static const auto page_flip_handler = [](int /*fd*/, unsigned int /*_frame*/,
                                                     unsigned int /*sec*/, unsigned int /*usec*/,
                                                     void* data) {
                bool& waiting_for_flip = *static_cast<bool*>(data);
                waiting_for_flip = false;
            };
            drmEventContext event_ctx = {.version = 2, .page_flip_handler = page_flip_handler};
            bool waiting_for_flip = true;
            drmModePageFlip(drm.fd, drm.crtc_id, back_buf.fb_id, DRM_MODE_PAGE_FLIP_EVENT,
                            &waiting_for_flip);

            // Wait for Flip
            while (waiting_for_flip) {
                fd_set fds;
                FD_ZERO(&fds);
                FD_SET(drm.fd, &fds);
                select(drm.fd + 1, &fds, NULL, NULL, NULL);
                drmHandleEvent(drm.fd, &event_ctx);
            }

            front_idx = back_idx;
        } else {
            drmModeDirtyFB(drm.fd, back_buf.fb_id, nullptr, 0);
        }
        frame_count++;

        // Limit FPS: Sleep if the frame finished faster than target duration
        const auto elapsed = std::chrono::steady_clock::now() - start_time;
        if (elapsed < target_frame_duration) {
            std::this_thread::sleep_for(target_frame_duration - elapsed);
        }
    }

    return 0;
}