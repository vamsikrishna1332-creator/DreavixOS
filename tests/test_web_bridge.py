import importlib.util
import pathlib
import unittest
from unittest import mock

path = pathlib.Path(__file__).resolve().parents[1] / "tools" / "web_bridge.py"
spec = importlib.util.spec_from_file_location("web_bridge", path)
bridge = importlib.util.module_from_spec(spec)
spec.loader.exec_module(bridge)

class WebBridgeTests(unittest.TestCase):
    def test_rejects_non_http(self):
        for url in ("file:///etc/passwd", "ftp://example.com", "http://user:pass@example.com"):
            with self.assertRaises(ValueError):
                bridge.safe_url(url)

    def test_rejects_local_addresses(self):
        with mock.patch.object(bridge.socket, "getaddrinfo", return_value=[
            (bridge.socket.AF_INET, bridge.socket.SOCK_STREAM, 6, "", ("127.0.0.1", 80))
        ]):
            with self.assertRaises(ValueError):
                bridge.safe_url("http://example.com/")

    def test_html_text(self):
        parser = bridge.PlainText()
        parser.feed("<h1>Hello</h1><script>secret()</script><p>World &amp; friends</p>")
        result = "".join(parser.parts)
        self.assertIn("Hello", result)
        self.assertIn("World & friends", result)
        self.assertNotIn("secret()", result)

if __name__ == "__main__":
    unittest.main()
