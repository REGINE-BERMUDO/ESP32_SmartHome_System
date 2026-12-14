"""Private Alexa custom skill reading the lab multisensor through RainMaker."""

import json
import math
import os
import time
from urllib.parse import urlencode
from urllib.request import Request, urlopen

API = "https://api.rainmaker.espressif.com/v1/"
MAX_AGE_SECONDS = 60


class ReadingUnavailable(Exception):
    pass


def request_json(path, payload=None, token=None):
    headers = {"Content-Type": "application/json"}
    if token:
        headers["Authorization"] = token
    request = Request(
        API + path,
        data=json.dumps(payload).encode() if payload is not None else None,
        headers=headers,
    )
    with urlopen(request, timeout=1.5) as response:
        return json.load(response)


def secrets_client():
    import boto3
    from botocore.config import Config

    return boto3.client(
        "secretsmanager",
        config=Config(connect_timeout=1, read_timeout=1, retries={"max_attempts": 0}),
    )


def read_cloud():
    client = secrets_client()
    secret_id = os.environ["RAINMAKER_SECRET_ARN"]
    secret = json.loads(client.get_secret_value(SecretId=secret_id)["SecretString"])
    # Match the Classic RainMaker CLI's login2 refresh flow and Authorization header.
    session = request_json("login2", {"refreshtoken": secret["refreshtoken"]})
    if not session.get("accesstoken"):
        raise ReadingUnavailable()
    if session.get("refreshtoken") and session["refreshtoken"] != secret["refreshtoken"]:
        secret["refreshtoken"] = session["refreshtoken"]
        client.put_secret_value(SecretId=secret_id, SecretString=json.dumps(secret))
    return request_json(
        "user/nodes/params?" + urlencode({"nodeid": secret["node_id"]}),
        token=session["accesstoken"],
    )


def validate_reading(params, now):
    reading = params["Multisensor"]
    temperature, humidity, sampled = (
        reading["Temperature"], reading["Humidity"], reading["Reading Time"]
    )
    if any(
        isinstance(value, bool)
        or not isinstance(value, (int, float))
        or not math.isfinite(value)
        for value in (temperature, humidity, sampled)
    ):
        raise ReadingUnavailable()
    # Match the DHT11 limits accepted by the device.
    if not (0 <= temperature <= 50 and 20 <= humidity <= 90):
        raise ReadingUnavailable()
    if not 0 <= now - sampled <= MAX_AGE_SECONDS:
        raise ReadingUnavailable()
    return temperature, humidity


def speak(text, end=True, card=None):
    return {
        "version": "1.0",
        "response": {
            "outputSpeech": {"type": "PlainText", "text": text},
            "shouldEndSession": end,
            **({"card": card} if card is not None else {}),
            **({} if end else {"reprompt": {"outputSpeech": {
                "type": "PlainText", "text": "Ask for temperature, humidity, or both."
            }}}),
        },
    }


def lambda_handler(event, context):
    system = event.get("context", {}).get("System", {})
    skill_id = os.environ.get("ALEXA_SKILL_ID")
    user_id = os.environ.get("ALEXA_USER_ID")
    # A private skill serves only its configured household and skill.
    if (
        not skill_id or not user_id
        or system.get("application", {}).get("applicationId") != skill_id
        or system.get("user", {}).get("userId") != user_id
    ):
        return speak("This account is not configured for the lab climate skill.")
    request = event.get("request", {})
    if request.get("type") == "SessionEndedRequest":
        return {"version": "1.0", "response": {}}
    intent = request.get("intent", {}).get("name")
    if request.get("type") == "LaunchRequest" or intent == "AMAZON.HelpIntent":
        return speak("Ask me for the lab temperature, humidity, or both.", end=False)
    if intent in ("AMAZON.StopIntent", "AMAZON.CancelIntent"):
        return speak("Goodbye.")
    if intent not in ("TemperatureIntent", "HumidityIntent", "ClimateIntent"):
        return speak("Please ask for temperature, humidity, or both.", end=False)
    try:
        temperature, humidity = validate_reading(read_cloud(), time.time())
    except Exception:
        # Never expose credentials, cloud responses or request data in speech or logs.
        return speak(
            "I cannot get a recent sensor reading. Check that the multisensor "
            "is online and has the latest firmware."
        )
    temp_text = f"The temperature is {temperature:.1f} degrees Celsius."
    humidity_text = f"The relative humidity is {humidity:.1f} percent."
    card = {
        "type": "Simple",
        "title": "Lab Climate - DHT11",
        "content": (
            f"Temperature: {temperature:.1f} \u00b0C\n"
            f"Relative humidity: {humidity:.1f} %"
        ),
    }
    if intent == "TemperatureIntent":
        return speak(temp_text, card=card)
    if intent == "HumidityIntent":
        return speak(humidity_text, card=card)
    return speak(temp_text + " " + humidity_text, card=card)
