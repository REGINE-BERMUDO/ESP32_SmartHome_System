"""Create an AWS secret without writing RainMaker credentials to disk."""

import argparse
import getpass
import json
from urllib.parse import urlencode

from src.skill import request_json


def main():
    import boto3

    parser = argparse.ArgumentParser()
    parser.add_argument("--node-id", required=True)
    parser.add_argument("--secret-name", default="lab-climate/rainmaker")
    parser.add_argument("--region", default="us-east-1")
    parser.add_argument("--refresh-token", action="store_true",
                        help="Prompt for an existing Classic CLI refresh token")
    args = parser.parse_args()
    if args.refresh_token:
        token = getpass.getpass("RainMaker Classic refresh token (hidden): ")
        session = request_json("login2", {"refreshtoken": token})
    else:
        username = input("RainMaker email: ").strip()
        password = getpass.getpass("RainMaker password (hidden): ")
        session = request_json("login2", {"user_name": username, "password": password})
        token = session.get("refreshtoken")
    if not token or not session.get("accesstoken"):
        raise SystemExit(
            "Login incomplete. For social login or MFA, use the official RainMaker "
            "CLI to sign in and rerun with --refresh-token."
        )
    token = session.get("refreshtoken", token)
    # Confirm ownership and schema before saving the credential.
    params = request_json(
        "user/nodes/params?" + urlencode({"nodeid": args.node_id}),
        token=session["accesstoken"],
    )
    if "Multisensor" not in params:
        raise SystemExit("The selected node does not contain Multisensor.")
    client = boto3.client("secretsmanager", region_name=args.region)
    secret = json.dumps({"refreshtoken": token, "node_id": args.node_id})
    try:
        result = client.create_secret(Name=args.secret_name, SecretString=secret)
    except client.exceptions.ResourceExistsException:
        result = client.put_secret_value(SecretId=args.secret_name, SecretString=secret)
    print("RainMaker secret ARN:", result["ARN"])


if __name__ == "__main__":
    try:
        main()
    except Exception:
        raise SystemExit("Setup failed. Check login, connectivity and AWS permissions.")
