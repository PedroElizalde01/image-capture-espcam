from __future__ import annotations

import time
from typing import Optional

import requests


class HttpClient:
    def __init__(
        self,
        base_url: str,
        timeout_s: float = 5.0,
        retries: int = 3,
        backoff_s: float = 0.3,
    ) -> None:
        self.base_url = base_url.rstrip("/")
        self.timeout_s = timeout_s
        self.retries = retries
        self.backoff_s = backoff_s
        self.session = requests.Session()

    def _request(self, method: str, path: str, **kwargs) -> requests.Response:
        url = f"{self.base_url}{path}"
        last_err: Optional[Exception] = None
        for attempt in range(self.retries):
            try:
                resp = self.session.request(method, url, timeout=self.timeout_s, **kwargs)
                resp.raise_for_status()
                return resp
            except Exception as exc:
                last_err = exc
                time.sleep(self.backoff_s * (attempt + 1))
        raise RuntimeError(f"HTTP request failed after {self.retries} attempts: {url}") from last_err

    def health(self) -> dict:
        resp = self._request("GET", "/health")
        return resp.json()

    def set_servo(self, angle: int) -> dict:
        resp = self._request("GET", "/servo", params={"angle": angle})
        return resp.json()

    def get_jpg(self) -> bytes:
        resp = self._request("GET", "/jpg")
        return resp.content

