#pragma once

#include "enum.h"
#include "../env.h"
#define ARDUINOJSON_ENABLE_ARDUINO_STRING 1
#include <ArduinoJson.h> // https://arduinojson.org/
#include <HTTPClient.h>

const long DOCUMENT_SIZE = 64 * 1024;
DynamicJsonDocument jsonDoc(DOCUMENT_SIZE);

typedef bool (*PHandler)(WiFiClient &json);

class ModRequest
{
private:
    String lastError;
public:
    const String &getLastError() const
    {
        return lastError;
    }

    const DynamicJsonDocument &getJson() const
    {
        return jsonDoc;
    }

    bool decodeData(WiFiClient &json)
    {
        Serial.print(F("\ndeserializeJson "));
        DeserializationError error = deserializeJson(jsonDoc, json); // Deserialize the JSON document
        if (error)
        { // Test if parsing succeeds.
            Serial.print(F("deserializeJson() failed: "));
            Serial.println(error.c_str());
            lastError = String("JSON: ") + error.c_str();
            return false;
        }

        JsonArrayConst items = jsonDoc["blocks"]["items"].as<JsonArrayConst>();
        if (items.isNull() || items.size() == 0 ||
            !jsonDoc["blocks"]["total"].is<int>() ||
            jsonDoc["blocks"]["total"].as<int>() != (int)items.size())
        {
            lastError = "Invalid layout: blocks.total / items";
            Serial.println(lastError);
            return false;
        }
        if (!jsonDoc["sleepSeconds"].is<int>() || jsonDoc["sleepSeconds"].as<int>() <= 0)
        {
            lastError = "Invalid sleepSeconds";
            Serial.println(lastError);
            return false;
        }

        Serial.print(F("\nDeserialization successful... "));

        return true;
    }

    bool fetchRequest(WiFiClient &wifiClient)
    {
        lastError = "";
        wifiClient.stop(); // close any connections before sending a new request
        HTTPClient http;

        Serial.println("Start connection to:" + WX_API_ENDPOINT_PATH);

        http.useHTTP10(true);
        http.setConnectTimeout(10000);
        http.setTimeout(15000);
        if (!http.begin(wifiClient, WX_API_ENDPOINT_PATH))
        {
            lastError = "Cannot initialize HTTP request";
            http.end();
            return false;
        }
        http.addHeader("a-t", WX_API_TOKEN);
        http.addHeader("d-w", String(EPD_WIDTH), false, false);
        http.addHeader("d-h", String(EPD_HEIGHT), false, false);

        int httpCode = http.GET();
        if (httpCode != HTTP_CODE_OK)
        {
            lastError = String("HTTP ") + String(httpCode);
            if (httpCode < 0)
                lastError += ": " + http.errorToString(httpCode);
            Serial.println(lastError);
            wifiClient.stop();
            http.end();
            return false;
        }

        //        String payload = http.getString(); Serial.println(payload); return false;  // used for debugging API problems

        bool handlerResult = this->decodeData(http.getStream());

        wifiClient.stop();
        http.end();
        return handlerResult;
    }
};
