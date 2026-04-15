"""Windows 시스템 트레이(메뉴바) 아이콘 뼈대.

실행: python tray_app.py

필요 패키지: pystray, Pillow  (requirements.txt 참고)
"""

from __future__ import annotations

import threading
from pathlib import Path
from typing import Callable, Optional

from PIL import Image, ImageDraw
from pystray import Icon, Menu, MenuItem


APP_NAME = "MyTrayApp"
ICON_PATH: Optional[Path] = None  # 예: Path(__file__).with_name("icon.ico")


def create_default_image(size: int = 64, active: bool = True) -> Image.Image:
    """아이콘 파일이 없을 때 쓸 기본 아이콘을 동적으로 생성한다."""
    bg = (30, 144, 255, 255) if active else (120, 120, 120, 255)
    fg = (255, 255, 255, 255)

    image = Image.new("RGBA", (size, size), (0, 0, 0, 0))
    draw = ImageDraw.Draw(image)
    draw.ellipse((2, 2, size - 2, size - 2), fill=bg)
    draw.ellipse((size * 0.3, size * 0.3, size * 0.7, size * 0.7), fill=fg)
    return image


def load_icon_image(active: bool) -> Image.Image:
    if ICON_PATH and ICON_PATH.exists():
        return Image.open(ICON_PATH)
    return create_default_image(active=active)


class TrayApp:
    """트레이 아이콘 컨트롤러.

    on_toggle / on_action 등 훅에 원하는 동작을 연결해서 사용하면 된다.
    """

    def __init__(
        self,
        name: str = APP_NAME,
        on_toggle: Optional[Callable[[bool], None]] = None,
        on_action: Optional[Callable[[], None]] = None,
    ) -> None:
        self.name = name
        self._active = True
        self._on_toggle = on_toggle
        self._on_action = on_action
        self._icon: Optional[Icon] = None

    # ---------- public API ----------
    def run(self) -> None:
        """블로킹 방식으로 트레이 루프를 실행한다."""
        self._icon = Icon(
            self.name,
            icon=load_icon_image(self._active),
            title=self.name,
            menu=self._build_menu(),
        )
        # 아이콘 준비 시 초기화 훅
        self._icon.run(setup=self._on_ready)

    def run_detached(self) -> threading.Thread:
        """별도 스레드에서 트레이를 실행한다."""
        thread = threading.Thread(target=self.run, name=f"{self.name}-tray", daemon=True)
        thread.start()
        return thread

    def notify(self, message: str, title: Optional[str] = None) -> None:
        """풍선 알림(지원되는 플랫폼에서)."""
        if self._icon is None:
            return
        self._icon.notify(message, title or self.name)

    def set_active(self, active: bool) -> None:
        """외부에서 상태를 제어할 수 있도록 노출."""
        if self._active == active:
            return
        self._active = active
        self._refresh_icon()
        if self._on_toggle:
            self._on_toggle(self._active)

    def stop(self) -> None:
        if self._icon is not None:
            self._icon.stop()

    # ---------- internals ----------
    def _on_ready(self, icon: Icon) -> None:
        icon.visible = True

    def _build_menu(self) -> Menu:
        return Menu(
            MenuItem(
                lambda _: f"상태: {'ON' if self._active else 'OFF'}",
                None,
                enabled=False,
            ),
            Menu.SEPARATOR,
            MenuItem("실행", self._handle_action, default=True),
            MenuItem(
                "활성화",
                self._handle_toggle,
                checked=lambda _: self._active,
            ),
            MenuItem("알림 테스트", lambda _: self.notify("안녕하세요!", self.name)),
            Menu.SEPARATOR,
            MenuItem("종료", self._handle_quit),
        )

    def _refresh_icon(self) -> None:
        if self._icon is None:
            return
        self._icon.icon = load_icon_image(self._active)
        self._icon.update_menu()

    # ---------- menu handlers ----------
    def _handle_action(self, _icon: Icon, _item: MenuItem) -> None:
        if self._on_action:
            self._on_action()
        else:
            self.notify("실행 훅이 연결되어 있지 않습니다.")

    def _handle_toggle(self, _icon: Icon, _item: MenuItem) -> None:
        self.set_active(not self._active)

    def _handle_quit(self, _icon: Icon, _item: MenuItem) -> None:
        self.stop()


def main() -> None:
    def on_toggle(active: bool) -> None:
        print(f"[{APP_NAME}] active = {active}")

    def on_action() -> None:
        print(f"[{APP_NAME}] 실행!")

    app = TrayApp(on_toggle=on_toggle, on_action=on_action)
    app.run()


if __name__ == "__main__":
    main()
