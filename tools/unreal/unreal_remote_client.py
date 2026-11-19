#!/usr/bin/env python3
# Copyright (c) 2026 Mert Gövse. All Rights Reserved.
"""
Unreal Engine 5.4 Remote Control & Automation Client
Connects Claude Code / CCGS to the live Unreal Engine Editor via Web Remote Control REST API.
Endpoints:
  - Info / Ping: GET http://localhost:30010/remote/info
  - Console Command: PUT http://localhost:30010/remote/console/cmd
  - Object Describe: PUT http://localhost:30010/remote/object/describe
  - Object Call: PUT http://localhost:30010/remote/object/call
  - Object Property: PUT http://localhost:30010/remote/object/property
"""

import sys
import json
import argparse
from typing import Any, Dict, Optional
import urllib.request
import urllib.error

DEFAULT_HOST = "127.0.0.1"
DEFAULT_PORT = 30010


class UnrealRemoteClient:
    """Client for Unreal Engine Web Remote Control HTTP service."""

    def __init__(self, host: str = DEFAULT_HOST, port: int = DEFAULT_PORT):
        self.base_url = f"http://{host}:{port}/remote"

    def _request(self, endpoint: str, data: Optional[Dict[str, Any]] = None, method: str = "GET") -> Dict[str, Any]:
        url = f"{self.base_url}{endpoint}"
        req = urllib.request.Request(url, method=method)
        req.add_header("Content-Type", "application/json")

        post_data = None
        if data is not None:
            post_data = json.dumps(data).encode("utf-8")

        try:
            with urllib.request.urlopen(req, data=post_data, timeout=5.0) as resp:
                body = resp.read().decode("utf-8")
                if not body:
                    return {"status": "ok", "code": resp.status}
                return json.loads(body)
        except urllib.error.URLError as e:
            return {"status": "error", "error": str(e), "connected": False}

    def ping(self) -> Dict[str, Any]:
        """Check if Unreal Editor Web Remote Control server is active."""
        res = self._request("/info", method="GET")
        if res.get("status") != "error":
            res["connected"] = True
        return res

    def execute_console_command(self, command: str) -> Dict[str, Any]:
        """Execute a console command in the Unreal Editor (e.g. 'stat fps', 'Automation RunTests')."""
        payload = {"Command": command}
        return self._request("/console/cmd", data=payload, method="PUT")

    def describe_object(self, object_path: str) -> Dict[str, Any]:
        """Query properties and methods of an object or actor."""
        payload = {"objectPath": object_path}
        return self._request("/object/describe", data=payload, method="PUT")

    def get_property(self, object_path: str, property_name: str) -> Dict[str, Any]:
        """Read a property value from an actor or component."""
        payload = {"objectPath": object_path, "propertyName": property_name}
        return self._request("/object/property", data=payload, method="PUT")

    def set_property(self, object_path: str, property_name: str, value: Any) -> Dict[str, Any]:
        """Modify a property value on an actor or component."""
        payload = {
            "objectPath": object_path,
            "propertyName": property_name,
            "access": "WRITE_ACCESS",
            "propertyValue": value,
        }
        return self._request("/object/property", data=payload, method="PUT")

    def call_function(self, object_path: str, function_name: str, parameters: Optional[Dict[str, Any]] = None) -> Dict[str, Any]:
        """Invoke a UFUNCTION / Blueprint event on an object."""
        payload = {
            "objectPath": object_path,
            "functionName": function_name,
            "parameters": parameters or {},
            "generateTransaction": True,
        }
        return self._request("/object/call", data=payload, method="PUT")


def main():
    parser = argparse.ArgumentParser(description="Unreal Engine Web Remote Control CLI Client")
    parser.add_argument("--host", default=DEFAULT_HOST, help="Remote Control host (default: 127.0.0.1)")
    parser.add_argument("--port", type=int, default=DEFAULT_PORT, help="Remote Control HTTP port (default: 30010)")
    parser.add_argument("--ping", action="store_true", help="Ping Unreal Editor server")
    parser.add_argument("--cmd", type=str, help="Execute console command")
    parser.add_argument("--describe", type=str, help="Describe object by path")
    parser.add_argument("--get-prop", nargs=2, metavar=("OBJECT", "PROP"), help="Get property value")
    parser.add_argument("--call", nargs=2, metavar=("OBJECT", "FUNC"), help="Call UFUNCTION on object")
    parser.add_argument("--params", type=str, default="{}", help="JSON parameters for function call")

    args = parser.parse_args()
    client = UnrealRemoteClient(host=args.host, port=args.port)

    if args.ping:
        result = client.ping()
        print(json.dumps(result, indent=2))
        sys.exit(0 if result.get("connected") else 1)

    if args.cmd:
        result = client.execute_console_command(args.cmd)
        print(json.dumps(result, indent=2))
        return

    if args.describe:
        result = client.describe_object(args.describe)
        print(json.dumps(result, indent=2))
        return

    if args.get_prop:
        result = client.get_property(args.get_prop[0], args.get_prop[1])
        print(json.dumps(result, indent=2))
        return

    if args.call:
        params = json.loads(args.params)
        result = client.call_function(args.call[0], args.call[1], params)
        print(json.dumps(result, indent=2))
        return

    # Default: ping
    result = client.ping()
    print(json.dumps(result, indent=2))


if __name__ == "__main__":
    main()
