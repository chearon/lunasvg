// Covers what loadImageResource() does with the surface the decoder callback
// gives back for an `<image>` element: nothing (the format is one the embedder
// cannot decode), a surface in an error state, or a usable surface.

#include <lunasvg.h>

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

namespace {

int failures = 0;

void check(bool ok, const char* what)
{
    std::printf("%s %s\n", ok ? "ok  " : "FAIL", what);
    if(!ok) {
        ++failures;
    }
}

// Any base64 payload will do: plutovg only decodes the base64 here, the bytes
// it yields are the callback's problem.
std::string documentWithImage()
{
    return "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"8\" height=\"8\">"
           "<image x=\"0\" y=\"0\" width=\"8\" height=\"8\""
           " href=\"data:image/webp;base64,bm90IGFuIGltYWdlIHRoaXMgc2lkZQ==\"/>"
           "</svg>";
}

lunasvg::GraphicsCallbacks callbacksWith(cairo_surface_t* (*decoder)(char*, int))
{
    lunasvg::GraphicsCallbacks callbacks;
    callbacks.setDecoderFn(decoder);
    return callbacks;
}

std::unique_ptr<lunasvg::Document> load(cairo_surface_t* (*decoder)(char*, int))
{
    auto callbacks = callbacksWith(decoder);
    const auto source = documentWithImage();
    return lunasvg::Document::loadFromData(source.data(), source.length(), callbacks);
}

uint32_t pixelAt(const lunasvg::Bitmap& bitmap, int x, int y)
{
    const auto* row = bitmap.data() + y * cairo_image_surface_get_stride(bitmap.surface());
    return reinterpret_cast<const uint32_t*>(row)[x];
}

} // namespace

int main()
{
    // A format the embedder cannot decode is ordinary input, not a fatal error.
    // The callback has no way to say so other than returning nothing.
    {
        auto document = load([](char*, int) -> cairo_surface_t* { return nullptr; });
        check(document != nullptr, "document with an undecodable image loads");
        if(document) {
            auto bitmap = document->renderToBitmap(8, 8, 0);
            check(!bitmap.isNull(), "document with an undecodable image renders");
        }
    }

    // Same for a surface that came back in an error state: cairo refuses to
    // hold user data on one, so it cannot own the decoded bytes either.
    {
        auto document = load([](char*, int) -> cairo_surface_t* {
            return cairo_image_surface_create(CAIRO_FORMAT_ARGB32, -1, -1);
        });
        check(document != nullptr, "document with a failed image surface loads");
        if(document) {
            auto bitmap = document->renderToBitmap(8, 8, 0);
            check(!bitmap.isNull(), "document with a failed image surface renders");
        }
    }

    // A surface the callback did decode is drawn, and the decoded bytes it was
    // handed are the surface's to free.
    {
        auto document = load([](char*, int) -> cairo_surface_t* {
            auto* surface = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, 1, 1);
            auto* pixel = reinterpret_cast<uint32_t*>(cairo_image_surface_get_data(surface));
            *pixel = 0xFFFF0000; // opaque red, premultiplied ARGB32
            cairo_surface_mark_dirty(surface);
            return surface;
        });
        check(document != nullptr, "document with a decodable image loads");
        if(document) {
            auto bitmap = document->renderToBitmap(8, 8, 0);
            check(!bitmap.isNull(), "document with a decodable image renders");
            if(!bitmap.isNull()) {
                check(pixelAt(bitmap, 4, 4) == 0xFFFF0000, "the decoded image is drawn");
            }
        }
    }

    if(failures > 0) {
        std::printf("%d check(s) failed\n", failures);
        return 1;
    }

    std::printf("all checks passed\n");
    return 0;
}
