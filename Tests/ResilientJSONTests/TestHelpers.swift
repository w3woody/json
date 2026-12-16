/**
 * Shared helpers for the ResilientJSON test suites.
 */

import Testing
import CxxStdlib
import ResilientJSON

/**
 * Parses the JSON and returns a value wrapper, failing the test if the
 * parser produced no root node at all.
 */
func parsedValue(_ json: String) throws -> resilientjson.json.JSONValue {
    let value = resilientjson.json.JSONValue(resilientjson.json.JSONTokenizer(std.string(json)))
    try #require(!value.isEmpty(), "expected a parsed root for: \(json)")
    return value
}
