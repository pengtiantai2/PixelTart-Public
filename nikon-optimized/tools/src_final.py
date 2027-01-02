class WindowTitle:
    def _fit_actions(self):
        b = self.win.quick_export
        b.setFixedWidth(72 if lang.language() == lang.DEFAULT else max(82, b.fontMetrics().horizontalAdvance(b.text()) + 21))
        self.win.export.setFixedWidth(64 if lang.language() == lang.DEFAULT else 72)
        self._arrange(self.width())
        try:
            import ctypes
            _u = ctypes.windll.user32
            _u.SetPropW.restype = ctypes.c_int
            _u.SetPropW(ctypes.c_void_p(int(self.win.winId())), 'NonRudeHWND', ctypes.c_void_p(1))
        except Exception:
            pass
