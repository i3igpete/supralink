"""Regression checks for concurrent release preparation and vehicle checks."""
import os
from pathlib import Path

from playwright.sync_api import expect, sync_playwright


def test_release_ui():
    html = (Path(__file__).resolve().parents[2] / "installer/index.html").read_text(encoding="utf-8")
    url = "http://127.0.0.1:63147/app/"
    library = {"Chart": "Bundled chart", "ChartDigest": "chart-a", "Saved": [], "Releases": []}
    with sync_playwright() as playwright:
        browser = playwright.chromium.launch(executable_path=os.getenv("SUPRALINK_TEST_CHROMIUM"))
        page = browser.new_page()
        page.route(url, lambda route: route.fulfill(body=html, content_type="text/html"))
        page.route("**/app/offline", lambda route: route.fulfill(json=library))
        release_lookups = []
        page.route("**/app/newest", lambda route: release_lookups.append(route))
        check_result = {"State": "checked", "Message": "Compatibility check passed."}
        page.route("**/app/install", lambda route: route.fulfill(json=check_result))
        page.goto(url)
        check = page.locator("#check")
        install = page.locator("#install")
        expect(page.locator("#downloadStatus")).to_have_text("Finding, downloading and checking the newest release…")
        check.click()
        expect(install).to_be_enabled()

        library["Releases"] = [{"ID": "1", "Tag": "new-dashboard"}]
        release_lookups.pop().fulfill(json=library)
        expect(page.locator("#newest")).to_be_enabled()
        expect(page.locator("#release")).to_have_value("")
        expect(install).to_be_enabled()

        chart_response = {**library, "ChartError": "Refresh failed"}
        page.route("**/app/chart", lambda route: route.fulfill(json=chart_response))
        update = page.locator("#update")
        update.click()
        expect(page.locator("#chartMessage")).to_have_text("Refresh failed")
        expect(install).to_be_enabled()

        chart_response.update(ChartError="", ChartResult="Chart updated", ChartDigest="chart-b")
        update.click()
        expect(page.locator("#chartMessage")).to_have_text("Chart updated")
        expect(install).to_be_disabled()

        # An older, in-flight check cannot grant approval after the chart changes.
        checks = []
        page.route("**/app/install", lambda route: checks.append(route))
        check.click()
        chart_response["ChartDigest"] = "chart-c"
        update.click()
        expect(update).to_be_enabled()
        checks.pop().fulfill(json=check_result)
        expect(check).to_be_enabled()
        expect(install).to_be_disabled()
        # The chart can finish updating between an install request and a
        # nonterminal trust/password response. That prompt must not authorize a retry.
        charts = []
        page.route("**/app/chart", lambda route: charts.append(route))
        dialog = page.locator("#operation")

        def begin_install():
            check.click()
            checks.pop().fulfill(json=check_result)
            expect(install).to_be_enabled()
            update.click()
            install.click()
            page.locator("#next").click()
            page.locator("#next").click()
            expect(page.locator("#meter")).to_be_visible()

        begin_install()
        chart_response["ChartDigest"] = "chart-d"
        charts.pop().fulfill(json=chart_response)
        expect(update).to_be_enabled()
        checks.pop().fulfill(json={"State": "trust", "Head": "fixture", "Fingerprint": "example"})
        expect(dialog).to_be_hidden()
        expect(page.locator("#vehicleStatus")).to_contain_text("Check compatibility again")
        expect(install).to_be_disabled()

        # A late catalog or chart response must preserve the installation
        # receipt, including the only displayed copy of the backup path.
        begin_install()
        receipt = "SupraLink installed. Save your backup path: fixture/GaugeDeck-example"
        checks.pop().fulfill(json={"State": "installed", "Message": receipt})
        expect(dialog).to_be_hidden()
        chart_response.update(ChartDigest="chart-e", Message="Download the offline files again for v2.")
        charts.pop().fulfill(json=chart_response)
        expect(update).to_be_enabled()
        expect(page.locator("#restart")).to_be_visible()
        expect(page.locator("#vehicleStatus")).to_have_text(receipt)
        expect(page.locator("#downloadStatus")).to_have_text(chart_response["Message"])
        browser.close()


def test_cached_payload_without_archive():
    html = (Path(__file__).resolve().parents[2] / "installer/index.html").read_text()
    url = "http://127.0.0.1:63147/app/"
    library = {
        "Chart": "Bundled chart",
        "ChartDigest": "chart-a",
        "Saved": [
            {"ID": "1", "Tag": "prepared-only"},
            {"ID": "2", "Tag": "with-archive", "ArchivePath": "/fixture/SupraLink-Dashboard.zip"},
        ],
        "Releases": [],
        "PreferredID": "1",
    }
    with sync_playwright() as playwright:
        browser = playwright.chromium.launch(executable_path=os.getenv("SUPRALINK_TEST_CHROMIUM"))
        page = browser.new_page()
        page.route(url, lambda route: route.fulfill(body=html, content_type="text/html"))
        page.route("**/app/offline", lambda route: route.fulfill(json=library))
        page.route("**/app/newest", lambda route: route.fulfill(json=library))
        checks = []

        def check_vehicle(route):
            checks.append(route.request.post_data_json)
            route.fulfill(json={"State": "checked", "Message": "Compatibility check passed."})

        page.route("**/app/install", check_vehicle)
        page.goto(url)
        expect(page.locator("#release")).to_have_value("1")
        expect(page.locator("#ready")).to_be_visible()
        expect(page.locator("#savedFile")).to_be_hidden()
        page.locator("#check").click()
        expect(page.locator("#install")).to_be_enabled()
        assert checks[0]["DownloadID"] == "1"

        page.locator("#release").select_option("2")
        expect(page.locator("#ready")).to_be_visible()
        expect(page.locator("#savedFile")).to_be_visible()
        expect(page.locator("#filename")).to_have_text(library["Saved"][1]["ArchivePath"])
        browser.close()


NO_INTERNET = "No internet connection. Connect this PC to the internet and choose Get newest release to get the newest SupraLink."
NO_GITHUB = {"Message": "Cannot reach GitHub. Check your internet connection and retry.", "NoConnection": True}


def test_newest_release_button():
    html = (Path(__file__).resolve().parents[2] / "installer/index.html").read_text(encoding="utf-8")
    url = "http://127.0.0.1:63147/app/"
    library = {"Chart": "Bundled chart", "ChartDigest": "chart-a", "Saved": [], "Releases": []}
    beta7 = {"ID": "7", "Tag": "v0.1.0-beta.7", "Beta": True}
    with sync_playwright() as playwright:
        browser = playwright.chromium.launch(executable_path=os.getenv("SUPRALINK_TEST_CHROMIUM"))
        page = browser.new_page()
        page.route(url, lambda route: route.fulfill(body=html, content_type="text/html"))
        page.route("**/app/offline", lambda route: route.fulfill(json=library))
        lookups = []
        page.route("**/app/newest", lambda route: lookups.append(route))
        page.goto(url)
        release = page.locator("#release")
        newest = page.locator("#newest")
        # The installer gets the newest release at startup.
        expect(page.locator("#downloadStatus")).to_have_text("Finding, downloading and checking the newest release…")
        expect(newest).to_be_disabled()
        # Without internet it says how to get the newest release.
        lookups.pop().fulfill(json={**library, **NO_GITHUB})
        expect(page.locator("#downloadStatus")).to_have_text(NO_INTERNET)
        expect(newest).to_be_enabled()
        expect(release).to_have_value("")

        # A failed lookup by button keeps the current selection.
        newest.click()
        expect(page.locator("#downloadStatus")).to_have_text("Finding, downloading and checking the newest release…")
        lookups.pop().fulfill(json={**library, **NO_GITHUB})
        expect(newest).to_be_enabled()
        expect(release).to_have_value("")
        expect(page.locator("#downloadStatus")).to_contain_text("Cannot reach GitHub")

        page.route("**/app/install", lambda route: route.fulfill(json={"State": "checked", "Message": "Compatibility check passed."}))
        page.locator("#check").click()
        expect(page.locator("#install")).to_be_enabled()
        newest.click()
        message = "v0.1.0-beta.7 is the newest release. It is selected and saved for offline use."
        lookups.pop().fulfill(json={**library, "Releases": [beta7], "Saved": [beta7], "NewestID": "7", "Message": message})
        expect(release).to_have_value("7")
        expect(page.locator("#ready")).to_be_visible()
        expect(page.locator("#downloadStatus")).to_have_text(message)
        # The selected dashboard changed, so the vehicle must be checked again.
        expect(page.locator("#install")).to_be_disabled()
        browser.close()


def test_offline_start_explains_how_to_get_the_newest_release():
    html = (Path(__file__).resolve().parents[2] / "installer/index.html").read_text(encoding="utf-8")
    url = "http://127.0.0.1:63147/app/"
    beta8 = {"ID": "8", "Tag": "v0.1.0-beta.8", "Beta": True}
    library = {"Chart": "Bundled chart", "ChartDigest": "chart-a", "Saved": [beta8], "Releases": [], "PreferredID": "8"}
    with sync_playwright() as playwright:
        browser = playwright.chromium.launch(executable_path=os.getenv("SUPRALINK_TEST_CHROMIUM"))
        page = browser.new_page()
        page.add_init_script("Object.defineProperty(navigator, 'onLine', {get: () => false})")
        page.route(url, lambda route: route.fulfill(body=html, content_type="text/html"))
        page.route("**/app/offline", lambda route: route.fulfill(json=library))
        lookups = []
        page.route("**/app/newest", lambda route: lookups.append(route))
        page.goto(url)
        expect(page.locator("#downloadStatus")).to_have_text(NO_INTERNET + " Until then, v0.1.0-beta.8 saved on this PC can be installed.")
        expect(page.locator("#release")).to_have_value("8")
        expect(page.locator("#check")).to_be_enabled()
        assert not lookups, "an offline PC must not try to reach GitHub"
        browser.close()


def test_startup_keeps_a_selected_local_build():
    html = (Path(__file__).resolve().parents[2] / "installer/index.html").read_text(encoding="utf-8")
    url = "http://127.0.0.1:63147/app/"
    local = {"ID": "local-0123456789ab", "Tag": "Local custom (0123456789ab)", "Local": True}
    beta8 = {"ID": "8", "Tag": "v0.1.0-beta.8", "Beta": True}
    library = {"Chart": "Bundled chart", "ChartDigest": "chart-a", "Saved": [local], "Releases": [], "PreferredID": local["ID"]}
    message = "v0.1.0-beta.8 is the newest release. It is selected and saved for offline use."
    with sync_playwright() as playwright:
        browser = playwright.chromium.launch(executable_path=os.getenv("SUPRALINK_TEST_CHROMIUM"))
        page = browser.new_page()
        page.route(url, lambda route: route.fulfill(body=html, content_type="text/html"))
        page.route("**/app/offline", lambda route: route.fulfill(json=library))
        page.route("**/app/newest", lambda route: route.fulfill(json={**library, "Saved": [local, beta8], "Releases": [beta8], "NewestID": "8", "Message": message}))
        page.goto(url)
        expect(page.locator("#downloadStatus")).to_have_text(message)
        expect(page.locator("#release")).to_have_value(local["ID"])
        expect(page.locator("#release option")).to_have_count(3)
        browser.close()


def test_outdated_bundled_dashboard_is_not_offered():
    html = (Path(__file__).resolve().parents[2] / "installer/index.html").read_text(encoding="utf-8")
    url = "http://127.0.0.1:63147/app/"
    library = {"Chart": "Bundled chart", "ChartDigest": "chart-a", "Saved": [], "Releases": [],
               "Newest": "v0.1.0-beta.8", "BundledOutdated": True,
               "Message": "v0.1.0-beta.8 is the newest release. Choose Get newest release to install it."}
    beta8 = {"ID": "8", "Tag": "v0.1.0-beta.8", "Beta": True}
    with sync_playwright() as playwright:
        browser = playwright.chromium.launch(executable_path=os.getenv("SUPRALINK_TEST_CHROMIUM"))
        page = browser.new_page()
        page.route(url, lambda route: route.fulfill(body=html, content_type="text/html"))
        page.route("**/app/offline", lambda route: route.fulfill(json=library))
        lookups = []
        page.route("**/app/newest", lambda route: lookups.append(route))
        page.goto(url)
        release = page.locator("#release")
        # The bundled dashboard is older than the newest release and nothing is
        # saved, so without internet nothing can be installed.
        expect(page.locator("#newest")).to_be_disabled()
        lookups.pop().fulfill(json={**library, **NO_GITHUB})
        expect(page.locator("#downloadStatus")).to_have_text(NO_INTERNET)
        expect(release.locator("option")).to_have_count(0)
        expect(page.locator("#check")).to_be_disabled()
        expect(page.locator("#download")).to_be_hidden()
        expect(page.locator("#refresh")).to_be_hidden()
        expect(page.locator("#developerHint")).to_be_hidden()
        page.locator("#newest").click()
        saved = "v0.1.0-beta.8 is the newest release. It is selected and saved for offline use."
        lookups.pop().fulfill(json={**library, "Releases": [beta8], "Saved": [beta8], "NewestID": "8", "Message": saved})
        expect(release).to_have_value("8")
        expect(release.locator("option")).to_have_count(1)
        expect(page.locator("#ready")).to_be_visible()
        expect(page.locator("#check")).to_be_enabled()
        browser.close()


def test_developer_mode_shortcut():
    html = (Path(__file__).resolve().parents[2] / "installer/index.html").read_text(encoding="utf-8")
    url = "http://127.0.0.1:63147/app/"
    beta7 = {"ID": "7", "Tag": "v0.1.0-beta.7", "Beta": True}
    beta8 = {"ID": "8", "Tag": "v0.1.0-beta.8", "Beta": True}
    library = {"Chart": "Bundled chart", "ChartDigest": "chart-a", "Saved": [], "Releases": [beta8], "Newest": "v0.1.0-beta.8"}
    switches = []

    def developer(route):
        on = route.request.post_data_json["On"]
        switches.append(on)
        route.fulfill(json={**library, "Releases": [beta8, beta7] if on else [beta8], "Developer": on})

    with sync_playwright() as playwright:
        browser = playwright.chromium.launch(executable_path=os.getenv("SUPRALINK_TEST_CHROMIUM"))
        page = browser.new_page()
        page.route(url, lambda route: route.fulfill(body=html, content_type="text/html"))
        page.route("**/app/offline", lambda route: route.fulfill(json=library))
        page.route("**/app/releases", lambda route: route.fulfill(json=library))
        page.route("**/app/developer", developer)
        page.route("**/app/download", lambda route: route.fulfill(json={**library, "Releases": [beta8, beta7], "Developer": True, "Saved": [beta7], "Message": "Release saved for offline use."}))
        page.route("**/app/newest", lambda route: route.fulfill(json=library))
        page.goto(url)
        release = page.locator("#release")
        expect(page.locator("#refresh")).to_be_hidden()
        expect(page.locator("#developerHint")).to_be_hidden()
        expect(release.locator("option")).to_have_count(2)

        # Ctrl+Shift+D asks first. Cancel leaves developer mode off.
        page.keyboard.press("Control+Shift+D")
        expect(page.locator("#promptTitle")).to_have_text("Developer mode")
        page.locator("#cancel").click()
        expect(page.locator("#operation")).to_be_hidden()
        assert switches == []

        page.keyboard.press("Control+Shift+D")
        page.locator("#next").click()
        expect(page.locator("#developerHint")).to_be_visible()
        expect(page.locator("#newestHint")).to_be_hidden()
        expect(page.locator("#refresh")).to_be_visible()
        assert switches == [True]
        release.select_option("7")
        expect(page.locator("#check")).to_be_disabled()
        page.locator("#download").click()
        expect(page.locator("#ready")).to_be_visible()
        expect(page.locator("#check")).to_be_enabled()
        expect(page.locator("#downloadStatus")).to_have_text("")

        # Pressed again, the shortcut turns developer mode off without asking.
        page.keyboard.press("Control+Shift+D")
        expect(page.locator("#developerHint")).to_be_hidden()
        expect(page.locator("#download")).to_be_hidden()
        expect(release).not_to_have_value("7")
        assert switches == [True, False]
        browser.close()


if __name__ == "__main__":
    test_release_ui()
    test_cached_payload_without_archive()
    test_newest_release_button()
    test_offline_start_explains_how_to_get_the_newest_release()
    test_startup_keeps_a_selected_local_build()
    test_outdated_bundled_dashboard_is_not_offered()
    test_developer_mode_shortcut()
