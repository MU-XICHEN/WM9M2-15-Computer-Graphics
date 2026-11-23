# Win32 Parent-Child Window Message Order

This document summarizes the order in which Win32 lifecycle messages are dispatched during the creation and destruction of parent and child windows.

## Terminology

- **`NC` (Non-Client Area)**: The outer frame of a window managed by the OS by default (title bar, borders, minimize/maximize/close buttons, menu bar, scrollbars).
- **Client Area**: The inner region of a window where the application draws or renders its content.
- **Lifecycle Pairs**:
  - `WM_NCCREATE` ↔ `WM_NCDESTROY`: Outer window frame creation and final teardown (binding/unbinding `HWND` and C++ pointers).
  - `WM_CREATE` ↔ `WM_DESTROY`: Application/client-level resource initialization and cleanup (graphics contexts, timers, child controls, `PostQuitMessage`).

---

## 1. Creation Order (Parent Before Child)

A child window requires a valid parent `HWND`, so the parent is always created first.

### Case A: Child Created Inside Parent's `WM_CREATE` (Most Common)

```text
1. Parent: WM_NCCREATE
2. Parent: WM_CREATE (enter)
   ├── 3. Child: WM_NCCREATE
   ├── 4. Child: WM_CREATE
   └── (Optional) Parent: WM_PARENTNOTIFY (WM_CREATE)
5. Parent: WM_CREATE (return)
```

### Case B: Child Created After Parent's `CreateWindowEx` Returns

```text
1. Parent: WM_NCCREATE
2. Parent: WM_CREATE
3. Child:  WM_NCCREATE
4. Child:  WM_CREATE
5. (Optional) Parent: WM_PARENTNOTIFY (WM_CREATE)
```

---

## 2. Destruction Order (`DestroyWindow(hParent)`)

Window destruction happens in **two distinct passes**:

- **`WM_DESTROY` is top-down** (Parent → Child).
- **`WM_NCDESTROY` is bottom-up** (Child → Parent).

```text
1. Parent: WM_DESTROY     (top-down: all child windows still exist)
2. Child:  WM_DESTROY
3. Child:  WM_NCDESTROY   (bottom-up: child finishes final teardown first)
4. Parent: WM_NCDESTROY   (absolute last message; all children are gone)
```
