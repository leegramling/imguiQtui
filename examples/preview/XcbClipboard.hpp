#pragma once

#include <string>
#include <xcb/xcb.h>

class XcbClipboard
{
public:
    XcbClipboard();
    ~XcbClipboard();
    XcbClipboard(const XcbClipboard&) = delete;
    XcbClipboard& operator=(const XcbClipboard&) = delete;
    void install();
    void poll();

private:
    xcb_atom_t atom(const char* name);
    const char* get();
    void set(const char* text);
    void handle(xcb_generic_event_t* event);
    xcb_connection_t* connection_ = nullptr;
    xcb_window_t window_ = XCB_WINDOW_NONE;
    xcb_atom_t clipboard_ = XCB_ATOM_NONE;
    xcb_atom_t utf8_ = XCB_ATOM_NONE;
    xcb_atom_t targets_ = XCB_ATOM_NONE;
    xcb_atom_t property_ = XCB_ATOM_NONE;
    std::string text_;
};
