#include "XcbClipboard.hpp"

#include <vsgImGui/imgui.h>

#include <cstdlib>
#include <cstring>
#include <poll.h>
#include <stdexcept>
#include <chrono>

XcbClipboard::XcbClipboard()
{
    int screenNumber = 0;
    connection_ = xcb_connect(nullptr, &screenNumber);
    if (!connection_ || xcb_connection_has_error(connection_))
    {
        if (connection_) xcb_disconnect(connection_);
        connection_ = nullptr;
        throw std::runtime_error("Cannot connect to XCB clipboard");
    }
    auto screen = xcb_setup_roots_iterator(xcb_get_setup(connection_));
    for (int i = 0; i < screenNumber && screen.rem; ++i) xcb_screen_next(&screen);
    if (!screen.rem)
    {
        xcb_disconnect(connection_);
        connection_ = nullptr;
        throw std::runtime_error("Cannot find XCB clipboard screen");
    }
    window_ = xcb_generate_id(connection_);
    xcb_create_window(connection_, 0, window_, screen.data->root, 0, 0, 1, 1, 0,
                      XCB_WINDOW_CLASS_INPUT_ONLY, XCB_COPY_FROM_PARENT, 0, nullptr);
    clipboard_ = atom("CLIPBOARD");
    utf8_ = atom("UTF8_STRING");
    targets_ = atom("TARGETS");
    property_ = atom("IMGUIUI_CLIPBOARD");
    xcb_flush(connection_);
}

XcbClipboard::~XcbClipboard()
{
    if (connection_) xcb_disconnect(connection_);
}

xcb_atom_t XcbClipboard::atom(const char* name)
{
    const auto cookie = xcb_intern_atom(connection_, 0, std::strlen(name), name);
    auto* reply = xcb_intern_atom_reply(connection_, cookie, nullptr);
    const auto result = reply ? reply->atom : XCB_ATOM_NONE;
    std::free(reply);
    return result;
}

void XcbClipboard::install()
{
    auto& platform = ImGui::GetPlatformIO();
    platform.Platform_ClipboardUserData = this;
    platform.Platform_GetClipboardTextFn = [](ImGuiContext*) -> const char* {
        return static_cast<XcbClipboard*>(ImGui::GetPlatformIO().Platform_ClipboardUserData)->get();
    };
    platform.Platform_SetClipboardTextFn = [](ImGuiContext*, const char* text) {
        static_cast<XcbClipboard*>(ImGui::GetPlatformIO().Platform_ClipboardUserData)->set(text);
    };
}

void XcbClipboard::set(const char* text)
{
    text_ = text ? text : "";
    xcb_set_selection_owner(connection_, window_, clipboard_, XCB_CURRENT_TIME);
    xcb_flush(connection_);
}

void XcbClipboard::handle(xcb_generic_event_t* event)
{
    if ((event->response_type & 0x7f) != XCB_SELECTION_REQUEST) return;
    const auto* request = reinterpret_cast<xcb_selection_request_event_t*>(event);
    xcb_selection_notify_event_t reply{};
    reply.response_type = XCB_SELECTION_NOTIFY;
    reply.time = request->time;
    reply.requestor = request->requestor;
    reply.selection = request->selection;
    reply.target = request->target;
    reply.property = XCB_ATOM_NONE;
    const auto property = request->property == XCB_ATOM_NONE ? request->target : request->property;
    if (request->selection == clipboard_ && request->target == targets_)
    {
        const xcb_atom_t supported[] = {targets_, utf8_};
        xcb_change_property(connection_, XCB_PROP_MODE_REPLACE, request->requestor, property,
                            XCB_ATOM_ATOM, 32, 2, supported);
        reply.property = property;
    }
    else if (request->selection == clipboard_ && request->target == utf8_)
    {
        xcb_change_property(connection_, XCB_PROP_MODE_REPLACE, request->requestor, property,
                            utf8_, 8, text_.size(), text_.data());
        reply.property = property;
    }
    xcb_send_event(connection_, 0, request->requestor, 0, reinterpret_cast<const char*>(&reply));
    xcb_flush(connection_);
}

void XcbClipboard::poll()
{
    while (auto* event = xcb_poll_for_event(connection_))
    {
        handle(event);
        std::free(event);
    }
}

const char* XcbClipboard::get()
{
    const auto ownerCookie = xcb_get_selection_owner(connection_, clipboard_);
    auto* owner = xcb_get_selection_owner_reply(connection_, ownerCookie, nullptr);
    const bool ours = owner && owner->owner == window_;
    std::free(owner);
    if (ours) return text_.c_str();
    xcb_delete_property(connection_, window_, property_);
    xcb_convert_selection(connection_, window_, clipboard_, utf8_, property_, XCB_CURRENT_TIME);
    xcb_flush(connection_);
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(500);
    while (std::chrono::steady_clock::now() < deadline)
    {
        while (auto* event = xcb_poll_for_event(connection_))
        {
            const auto type = event->response_type & 0x7f;
            if (type == XCB_SELECTION_NOTIFY)
            {
                const auto* notification = reinterpret_cast<xcb_selection_notify_event_t*>(event);
                const bool valid = notification->selection == clipboard_ && notification->property == property_;
                std::free(event);
                if (!valid) return nullptr;
                const auto cookie = xcb_get_property(connection_, 1, window_, property_, utf8_, 0, 1024 * 1024);
                auto* reply = xcb_get_property_reply(connection_, cookie, nullptr);
                if (!reply || reply->type != utf8_ || reply->bytes_after != 0)
                {
                    std::free(reply);
                    return nullptr;
                }
                text_.assign(static_cast<const char*>(xcb_get_property_value(reply)), xcb_get_property_value_length(reply));
                std::free(reply);
                return text_.c_str();
            }
            handle(event);
            std::free(event);
        }
        const auto remaining = std::chrono::duration_cast<std::chrono::milliseconds>(deadline - std::chrono::steady_clock::now()).count();
        if (remaining <= 0) break;
        pollfd descriptor{xcb_get_file_descriptor(connection_), POLLIN, 0};
        if (::poll(&descriptor, 1, static_cast<int>(remaining)) <= 0) break;
    }
    return nullptr;
}
