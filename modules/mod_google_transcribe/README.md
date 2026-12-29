# mod_google_transcribe

A Freeswitch module that generates real-time transcriptions on a Freeswitch channel by using Google's Speech-to-Text API.

## Google credentials

The module takes the Google service account key from the first of these that is set:

1. The channel variable `GOOGLE_APPLICATION_CREDENTIALS`, which holds the JSON key itself.
2. The environment variable `GOOGLE_CREDENTIALS_SECRET_ID`, which holds the name or ARN of an AWS Secrets Manager secret whose text value is the JSON key.
3. The environment variable `GOOGLE_APPLICATION_CREDENTIALS`, which holds the path of the JSON key file.

The module reads the AWS secret once, when it loads, and keeps the key in memory. To use a new key, restart FreeSWITCH. The AWS SDK finds the role and the region in its usual way, for example from an EKS service account.

If the secret cannot be read, or is not a service account key, the module does not load. Set `critical="true"` on the module in `modules.conf.xml` to stop FreeSWITCH in that case.

The build needs the `secretsmanager` library of the [AWS SDK for C++](https://github.com/aws/aws-sdk-cpp).

To run the tests of the AWS part, from this directory:

```bash
c++ -std=c++17 aws_secret.cpp test/aws_secret_test.cpp -laws-cpp-sdk-secretsmanager -laws-cpp-sdk-core -o /tmp/aws_secret_test && /tmp/aws_secret_test
```

## API

### Commands
The freeswitch module exposes the following API commands:

```
uuid_google_transcribe <uuid> start <lang-code> [interim]
```

```bash
uuid_google_transcribe2 <uuid> start <lang-code> [interim] (bool) [single-utterence](bool) [seperate-recognition](bool) [max-alternatives](int) [profinity-filter](bool) [word-time](bool) [punctuation](bool) [model](string) [enhanced](bool) [hints](word seperated by , and no spaces) [play-file] (play file path)
```
Example:
```bash
bgapi uuid_google_transcribe2 312033b6-4b2a-48d8-be0c-5f161aec2b3e start en-US true true true 5 true true true command_and_search true yes,no,hello https://www2.cs.uic.edu/~i101/SoundFiles/CantinaBand60.wav

```
Attaches media bug to channel and performs streaming recognize request.
- `uuid` - unique identifier of Freeswitch channel
- `lang-code` - a valid Google [language code](https://cloud.google.com/speech-to-text/docs/languages) to use for speech recognition
- `interim` - If the 'interim' keyword is present then both interim and final transcription results will be returned; otherwise only final transcriptions will be returned

```
uuid_google_transcribe <uuid> stop
```
Stop transcription on the channel.

### Command Variables
Additional google speech options can be set through freeswitch channel variables for uuid_google_transcribe and  in the command line for uuid_google_transcribe2

| variable | Description |
| --- | ----------- |
| GOOGLE_SPEECH_SINGLE_UTTERANCE | [read this](https://cloud.google.com/speech-to-text/docs/reference/rpc/google.cloud.speech.v1#google.cloud.speech.v1.StreamingRecognitionConfig.FIELDS.bool.google.cloud.speech.v1.StreamingRecognitionConfig.single_utterance) |
| GOOGLE_SPEECH_SEPARATE_RECOGNITION_PER_CHANNEL | [read this](https://cloud.google.com/speech-to-text/docs/reference/rpc/google.cloud.speech.v1#google.cloud.speech.v1.RecognitionConfig.FIELDS.bool.google.cloud.speech.v1.RecognitionConfig.enable_separate_recognition_per_channel) |
| GOOGLE_SPEECH_MAX_ALTERNATIVES | [read this](https://cloud.google.com/speech-to-text/docs/reference/rpc/google.cloud.speech.v1#google.cloud.speech.v1.RecognitionConfig.FIELDS.int32.google.cloud.speech.v1.RecognitionConfig.max_alternatives) |
| GOOGLE_SPEECH_PROFANITY_FILTER | [read this](https://cloud.google.com/speech-to-text/docs/reference/rpc/google.cloud.speech.v1#google.cloud.speech.v1.RecognitionConfig.FIELDS.bool.google.cloud.speech.v1.RecognitionConfig.profanity_filter) |
| GOOGLE_SPEECH_ENABLE_WORD_TIME_OFFSETS | [read this](https://cloud.google.com/speech-to-text/docs/reference/rpc/google.cloud.speech.v1#google.cloud.speech.v1.RecognitionConfig.FIELDS.bool.google.cloud.speech.v1.RecognitionConfig.enable_word_time_offsets) |
| GOOGLE_SPEECH_ENABLE_AUTOMATIC_PUNCTUATION | [read this](https://cloud.google.com/speech-to-text/docs/reference/rpc/google.cloud.speech.v1#google.cloud.speech.v1.RecognitionConfig.FIELDS.bool.google.cloud.speech.v1.RecognitionConfig.enable_automatic_punctuation) |
| GOOGLE_SPEECH_MODEL | [read this](https://cloud.google.com/speech-to-text/docs/reference/rpc/google.cloud.speech.v1#google.cloud.speech.v1.RecognitionConfig.FIELDS.string.google.cloud.speech.v1.RecognitionConfig.model) |
| GOOGLE_SPEECH_USE_ENHANCED | [read this](https://cloud.google.com/speech-to-text/docs/reference/rpc/google.cloud.speech.v1#google.cloud.speech.v1.RecognitionConfig.FIELDS.bool.google.cloud.speech.v1.RecognitionConfig.use_enhanced) |
| GOOGLE_SPEECH_HINTS | [read this](https://cloud.google.com/speech-to-text/docs/reference/rpc/google.cloud.speech.v1#google.cloud.speech.v1.SpeechContext.FIELDS.repeated.string.google.cloud.speech.v1.SpeechContext.phrases) |



### Events
`google_transcribe::transcription` - returns an interim or final transcription.  The event contains a JSON body describing the transcription result:
```js
{
	"stability": 0,
	"is_final": true,
	"alternatives": [{
		"confidence": 0.96471,
		"transcript": "Donny was a good bowler, and a good man"
	}]
}
```

`google_transcribe::end_of_utterance` - returns an indication that an utterance has been detected.  This may be returned prior to a final transcription.  This event is only returned when GOOGLE_SPEECH_SINGLE_UTTERANCE is set to true.

`google_transcribe::end_of_transcript` - returned when a transcription operation has completed. If a final transcription has not been returned by now, it won't be. This event is only returned when GOOGLE_SPEECH_SINGLE_UTTERANCE is set to true.

`google_transcribe::no_audio_detected` - returned when google has returned an error indicating that no audio was received for a lengthy period of time.

`google_transcribe::max_duration_exceeded` - returned when google has returned an an indication that a long-running transcription has been stopped due to a max duration limit (305 seconds) on their side.  It is the applications responsibility to respond by starting a new transcription session, if desired.

## Usage
When using [drachtio-fsrmf](https://www.npmjs.com/package/drachtio-fsmrf), you can access this API command via the api method on the 'endpoint' object.
```js
ep.api('uuid_google_transcribe', `${ep.uuid} start en-US`);  
```
## Examples
[google_transcribe.js](../../examples/google_transcribe.js)