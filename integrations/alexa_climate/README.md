# Lab Climate Alexa skill

Ask Alexa for temperature, humidity, or both from this project's RainMaker
multisensor. The skill reads cloud parameters and speaks the latest valid
sample if it is no more than 60 seconds old.

This is a private development skill for one household and one RainMaker
node. Activation needs an Amazon Developer account, an AWS account and a
RainMaker account with access to the multisensor. AWS Lambda and Secrets
Manager usage can incur charges. No cloud resources have been deployed.

## Commands

- “Alexa, ask lab climate for the temperature.”
- “Alexa, ask lab climate for the humidity.”
- “Alexa, ask lab climate for temperature and humidity.”

The custom invocation “ask lab climate” is required for these commands.
Plug power commands still use the existing ESP RainMaker smart home skill.

Every successful reading request also sends a Simple card with both
DHT11 values, even if the spoken question asks for only one.

```text
Lab Climate - DHT11
Temperature: 23.4 °C
Relative humidity: 54.0 %
```

The values above are an example. The card uses the validated cloud sample.
Temperature remains in Celsius in the card and spoken response.
View skill cards in the Alexa app's Activity page. Compatible Alexa
screens may also show them. Invalid or stale readings produce no data card.
This does not customize the separate RainMaker device tile in Alexa.

For that tile or native Alexa answers, set Alexa's temperature measurement
unit to Celsius in the app's settings or the Echo device's Measurement
Units settings, depending on your app version and device. That preference
is managed by your Amazon account. The ESP32 OLED already displays Celsius
and humidity.

## 1. Update the multisensor

The firmware now declares the standard temperature-sensor device type and
temperature as its primary parameter. It retains the Multisensor name,
Temperature, Humidity and Light Status fields and adds Reading Time,
which is Unix time in seconds from a successful climate report.

Upload the new application to the confirmed multisensor port. COM23 was
the last confirmed assignment.

```powershell
pio run -d firmware/multisensor -t upload --upload-port COM23
pio device monitor --port COM23 --baud 115200
```

Wait for MQTT, time synchronization and valid DHT readings.
If time is not synchronized or no new valid reading is available, the skill
declines to speak old or invalid values.

## 2. Create the private Alexa skill

1. Open the [Alexa Developer Console](https://developer.amazon.com/alexa/console/ask).
2. Create a **Custom** skill named **Lab Climate**, using **English (US)**,
   **Provision your own** hosting and the **Start from scratch** template.
3. In the interaction model's JSON editor, import [model.json](model.json).
   Save and build the model. The invocation name is **lab climate**.
4. Copy the skill ID for the AWS deployment. Leave the skill in development.

No custom RainMaker OAuth client is needed. This lab skill uses a
RainMaker credential stored in your own AWS secret and restricts access
to your configured Alexa user. It is unsuitable for publication as a
multi-user skill without per-user account linking.

## 3. Store the RainMaker credential

Install and authenticate the [AWS CLI](https://docs.aws.amazon.com/cli/latest/userguide/getting-started-install.html)
and [AWS SAM CLI](https://docs.aws.amazon.com/serverless-application-model/latest/developerguide/install-sam-cli.html).
Use **us-east-1** for this English (US) lab deployment.
Use a local Python environment with boto3 installed.

Run from this directory, replacing NODE_ID with the Multisensor Node ID
shown in its startup log.

```powershell
python -m pip install boto3
python configure_secret.py --node-id NODE_ID --region us-east-1
```

Enter your RainMaker credentials in the local terminal prompts. The
password is hidden and is not saved. The script checks node access, then
stores only the refresh token and node ID in AWS Secrets Manager.
Use the returned secret ARN in deployment.

For social login or MFA, sign in through the
[official RainMaker CLI](https://docs.rainmaker.espressif.com/docs/dev/dashboard-cli/rainmaker-cli-user-guide/)
and rerun with `--refresh-token` to enter that session's refresh token in
a hidden prompt. Do not paste credentials or tokens into chat.
Rerun the setup script if the refresh session expires or is revoked.

## 4. Deploy the Lambda endpoint

```powershell
sam validate --template-file template.yaml
sam deploy --guided --template-file template.yaml
```

Use a stack name such as `lab-climate`, region `us-east-1`, your skill ID,
the secret ARN and an initial AlexaUserId value of `pending`.
Allow the execution role creation. The template gives the function access
to this specific secret and restricts invocation to the skill ID.

Set the Alexa skill's default AWS Lambda endpoint to the ARN returned by
the stack. Enable development testing in the Alexa console and invoke
“open lab climate”. The initial response says the account is not configured.
In the simulator's **Skill I/O → JSON Input**, find
`context.System.user.userId`. Set AlexaUserId to that value by running
`sam deploy --guided --template-file template.yaml` again.

The two-pass setup binds access to the Alexa household. The handler never
reads RainMaker data for an unconfigured user. Keep the user ID local.

## 5. Verify in Alexa

Use the same Amazon account in the Alexa app and developer console.
Test all three commands with a recently reported sensor sample. Record
what Alexa says and compare it with RainMaker and the OLED.

The skill uses the Classic RainMaker API at
`https://api.rainmaker.espressif.com/v1/`, the login2 refresh endpoint and
the node parameter read endpoint. It does not write device parameters.
It speaks Celsius and percent relative humidity.

## Local verification and current status

From the repository root, run the tests without AWS credentials.

```powershell
python -m unittest discover -s integrations/alexa_climate -v
```

On December 14, 2026, 13 tests passed and the multisensor application
built successfully. Tests use simulated API responses. AWS deployment,
real RainMaker credential access, Alexa discovery and spoken responses on
an actual Alexa device remain unverified. The updated firmware has not
been flashed as part of this change.

## References

- [RainMaker CLI source for Classic API behavior](https://github.com/espressif/esp-rainmaker-cli/tree/master/rmaker_lib)
- [RainMaker voice assistant guide](https://docs.rainmaker.espressif.com/docs/dev/firmware/fw_usage_guides/voice-assistant-usage/)
- [Alexa humidity interface and its absence of voice utterances](https://www.developer.amazon.com/ja/docs/alexaplus/device-apis/alexa-humiditysensor)
- [Hosting a custom skill in Lambda](https://developer.amazon.com/en-US/docs/alexa/custom-skills/host-a-custom-skill-as-an-aws-lambda-function.html)
- [Displaying custom skill cards in Alexa](https://developer.amazon.com/en-US/docs/alexa/custom-skills/include-a-card-in-your-skills-response.html)
- [Alexa temperature unit preferences](https://developer.amazon.com/en-US/docs/alexa/custom-skills/device-settings-api-reference.html)
