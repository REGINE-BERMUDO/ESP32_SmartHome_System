import copy
import json
from pathlib import Path
import unittest
from unittest.mock import patch, MagicMock

from src import skill

NOW = 1800000000
READING = {"Multisensor": {
    "Temperature": 23.4, "Humidity": 54.0, "Reading Time": NOW - 6
}}


def event(intent="ClimateIntent", kind="IntentRequest"):
    return {
        "context": {"System": {
            "application": {"applicationId": "lab-skill"},
            "user": {"userId": "lab-user"},
        }},
        "request": {"type": kind, "intent": {"name": intent}},
    }


class SkillTests(unittest.TestCase):
    def setUp(self):
        self.env = patch.dict("os.environ", {
            "ALEXA_SKILL_ID": "lab-skill", "ALEXA_USER_ID": "lab-user",
            "RAINMAKER_SECRET_ARN": "secret-arn",
        }, clear=True)
        self.env.start()
        self.addCleanup(self.env.stop)

    def respond(self, intent="ClimateIntent", data=READING):
        with patch.object(skill, "read_cloud", return_value=data), patch.object(
            skill.time, "time", return_value=NOW
        ):
            return skill.lambda_handler(event(intent), None)["response"]["outputSpeech"]["text"]

    def test_temperature(self):
        self.assertEqual(self.respond("TemperatureIntent"),
                         "The temperature is 23.4 degrees Celsius.")

    def test_humidity(self):
        self.assertEqual(self.respond("HumidityIntent"),
                         "The relative humidity is 54.0 percent.")

    def test_both(self):
        self.assertIn("23.4 degrees Celsius", self.respond())
        self.assertIn("54.0 percent", self.respond())

    def test_all_reading_intents_display_celsius_and_humidity(self):
        for intent in ("TemperatureIntent", "HumidityIntent", "ClimateIntent"):
            with self.subTest(intent=intent), patch.object(
                skill, "read_cloud", return_value=READING
            ), patch.object(skill.time, "time", return_value=NOW):
                response = skill.lambda_handler(event(intent), None)["response"]
                self.assertEqual(response["card"], {
                    "type": "Simple",
                    "title": "Lab Climate - DHT11",
                    "content": "Temperature: 23.4 \u00b0C\nRelative humidity: 54.0 %",
                })
                self.assertNotIn("Fahrenheit", json.dumps(response))

    def test_stale_reading_has_no_display_card(self):
        data = copy.deepcopy(READING)
        data["Multisensor"]["Reading Time"] = NOW - 61
        with patch.object(skill, "read_cloud", return_value=data), patch.object(
            skill.time, "time", return_value=NOW
        ):
            response = skill.lambda_handler(event(), None)["response"]
        self.assertNotIn("card", response)

    def test_stale_invalid_missing_and_future_readings(self):
        for key, values in {
            "Reading Time": [NOW - 61, NOW + 1, 0, None, True],
            "Temperature": [-1, 51, float("nan"), True, "23"],
            "Humidity": [-1, 91, float("inf"), False, "54"],
        }.items():
            for value in values:
                data = copy.deepcopy(READING)
                data["Multisensor"][key] = value
                with self.subTest(key=key, value=value):
                    self.assertIn("cannot get a recent", self.respond(data=data))
        self.assertIn("cannot get a recent", self.respond(data={"Multisensor": {}}))

    def test_age_boundary(self):
        data = copy.deepcopy(READING)
        data["Multisensor"]["Reading Time"] = NOW - 60
        self.assertNotIn("cannot", self.respond(data=data))

    def test_unconfigured_wrong_skill_and_wrong_user_never_read_cloud(self):
        with patch.object(skill, "read_cloud") as read:
            for field in ("application", "user"):
                data = event()
                data["context"]["System"][field] = {}
                self.assertIn("not configured", json.dumps(skill.lambda_handler(data, None)))
            with patch.dict("os.environ", {}, clear=True):
                self.assertIn("not configured", json.dumps(skill.lambda_handler(event(), None)))
            read.assert_not_called()

    def test_timeout_does_not_expose_secret(self):
        with patch.object(skill, "read_cloud", side_effect=TimeoutError("secret token")):
            response = json.dumps(skill.lambda_handler(event(), None))
        self.assertIn("cannot get a recent", response)
        self.assertNotIn("secret token", response)

    def test_launch_help_stop_fallback_do_not_read_cloud(self):
        with patch.object(skill, "read_cloud") as read:
            launch = skill.lambda_handler(event(kind="LaunchRequest"), None)
            self.assertFalse(launch["response"]["shouldEndSession"])
            for intent in ("AMAZON.HelpIntent", "AMAZON.StopIntent", "AMAZON.FallbackIntent"):
                self.assertIn("outputSpeech", skill.lambda_handler(event(intent), None)["response"])
            ended = skill.lambda_handler(event(kind="SessionEndedRequest"), None)
            self.assertEqual(ended["response"], {})
            read.assert_not_called()

    def test_refresh_and_node_query_contract(self):
        client = MagicMock()
        client.get_secret_value.return_value = {"SecretString": json.dumps({
            "refreshtoken": "old", "node_id": "node",
        })}
        with patch.object(skill, "secrets_client", return_value=client), patch.object(
            skill, "request_json", side_effect=[
                {"accesstoken": "access", "refreshtoken": "new"}, READING
            ]
        ) as api:
            self.assertEqual(skill.read_cloud(), READING)
            self.assertEqual(api.call_args_list[0].args, ("login2", {"refreshtoken": "old"}))
            self.assertEqual(api.call_args_list[1].args, ("user/nodes/params?nodeid=node",))
            self.assertEqual(api.call_args_list[1].kwargs["token"], "access")
            saved = json.loads(client.put_secret_value.call_args.kwargs["SecretString"])
            self.assertEqual(saved["refreshtoken"], "new")

    def test_failed_refresh_never_reads_node(self):
        client = MagicMock()
        client.get_secret_value.return_value = {"SecretString": json.dumps({
            "refreshtoken": "old", "node_id": "node",
        })}
        with patch.object(skill, "secrets_client", return_value=client), patch.object(
            skill, "request_json", return_value={"status": "failure"}
        ) as api:
            with self.assertRaises(skill.ReadingUnavailable):
                skill.read_cloud()
            self.assertEqual(api.call_count, 1)

    def test_model_matches_handlers(self):
        model = json.loads((Path(__file__).parent / "model.json").read_text())
        names = {x["name"] for x in model["interactionModel"]["languageModel"]["intents"]}
        self.assertTrue({"TemperatureIntent", "HumidityIntent", "ClimateIntent"} <= names)


if __name__ == "__main__":
    unittest.main()
