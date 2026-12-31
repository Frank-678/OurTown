"""Optional end-to-end check. Build first, then use Python Playwright + Chromium."""
import os
from pathlib import Path
from playwright.sync_api import sync_playwright

URL = (Path(__file__).resolve().parents[1] / "build/OurTown.html").as_uri()


def check(browser, width, height):
    page = browser.new_page(viewport={"width": width, "height": height}, offline=True)
    page.set_default_timeout(3500)
    errors = []
    page.on("pageerror", lambda exc: errors.append(str(exc)))
    page.goto(URL)
    find = page.locator

    def click(key, value=None):
        selector = f'[data-go="{key}"]'
        if value is not None:
            selector += f'[data-val="{value}"]'
        find(("dialog " if find("dialog").is_visible() else "") + selector + ":visible").click()

    def submit():
        find("dialog form button.gold").click()
        assert not find("dialog").is_visible(), find("#err").inner_text()

    def fits():
        assert page.evaluate("document.documentElement.scrollWidth <= innerWidth")
        if find("dialog").is_visible():
            assert find("dialog").evaluate("d=>d.scrollWidth <= d.clientWidth")

    def win(key="A"):
        click("winner", key)

    def use(action):
        click("catalog", "")
        click("action", action)

    find(".person").first.wait_for()
    # While an offer is pending there must be no verdict or penalty.
    click("report")
    find("#from").select_option("B")
    find("#to").select_option("A")
    click("submitReport")
    assert "谁想抢举报" in find("#panel").inner_text()
    click("claim", "C")
    assert "最初举报的 阿蓝 扣 0.5 血" in find("#panel").inner_text()
    assert "1.5" in find('[data-go="winner"][data-val="B"]').inner_text()
    assert "5" in find('[data-go="winner"][data-val="C"]').inner_text()
    fits()
    click("list")
    click("site", "tower")
    assert "魔杖" in find("dialog").inner_text()
    click("close")
    click("list")
    win()
    click("action", "open A")
    assert "可行" in find("#preview").inner_text()
    submit()
    win()
    click("site", "church")
    click("action", "pray")
    find("#spell").select_option("peace")
    assert "无意违规" in find("#preview").inner_text()
    find("#cheat").check()
    assert "有意违规" in find("#preview").inner_text()
    click("close")
    click("site", "B")
    click("action", "move B:inside")
    assert "门外" in find("#preview").inner_text()
    submit()
    win()
    use("in")
    assert "违规" in find("#preview").inner_text()
    submit()
    page.reload()
    click("report")
    find("#from").select_option("B")
    find("#to").select_option("A")
    click("submitReport")
    assert "谁想抢举报" in find("#panel").inner_text()
    page.reload()
    click("claim", "C")
    assert "是否反抗" in find("#panel").inner_text()
    click("response", "admit")
    assert "谁赢了" in find("#panel").inner_text()
    win()
    assert "门外" in find("#panel").inner_text()
    for i in range(4):
        if i:
            win()
        page.keyboard.press("/")
        find("#find").fill("取刀")
        click("action", "takeKnife")
        if i >= 2:
            find("#reward").select_option("normal" if i == 2 else "flying")
        submit()
    click("players")
    assert "小刀#4、飞刀#5" in find("dialog").inner_text()
    click("close")
    click("undo")
    click("rewind")
    assert "轮到你" in find("#panel").inner_text()
    use("move")
    find("#at").select_option("tower:3")
    submit()
    click("report")
    find("#from").select_option("C")
    find("#to").select_option("A")
    click("submitReport")
    click("confirmContest")
    click("response", "contest")
    find("#accused").select_option("scissors")
    click("point")
    assert "赢得点杀" in find("#panel").inner_text()
    click("start")
    find("#size").select_option("2")
    find("#practice").select_option("0")
    fits()
    click("terms")
    for box in find(".agree").all():
        box.check()
    click("begin")
    win()
    click("refuse")
    assert not find('[data-go="undo"]').is_visible()
    use("out")
    assert not find("#preview").inner_text()
    submit()
    assert "违规" not in find("main").inner_text()
    win("B")
    assert "回滚" in find("#log").inner_text()
    click("start")
    find("#size").select_option("12")
    click("terms")
    for box in find(".agree").all():
        box.check()
    click("begin")
    assert find(".sites button").count() == 15
    fits()
    win("L")
    page.keyboard.press("/")
    click("action", "raw")
    find("#raw").fill("open L")
    submit()
    assert not errors, errors
    page.close()
    print(f"Offline browser {width}x{height} passed")


if __name__ == "__main__":
    with sync_playwright() as w:
        browser = w.chromium.launch(executable_path=os.environ.get("CHROMIUM"))
        for dims in [(1370, 850), (390, 844), (320, 700)]:
            check(browser, *dims)
        browser.close()
