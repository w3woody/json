/**
 * @file JSONData.h
 * @author William Woody
 * @date 7/3/25
 * @copyright 2025 William Woody All rights reserved.
 * @brief JSONData.h Defines the various data objects used by our
 * JSON DOM Model, along with routines for building from a JSON
 * string, and constructing by hand.
 *
 * Fuller description of what this does
 */

#ifndef JSONDATA_H
#define JSONDATA_H

#include <string>
#include <map>

namespace resilientjson::json {

/****************************************************************************/
/*																			*/
/*	JSON Data Objects														*/
/*																			*/
/****************************************************************************/

/**
 * @class JSONNode
 * @brief Abstract base class for all JSON value nodes
 *
 * Provides the common interface for all types of JSON values
 * in the object hierarchy.
 */
class JSONNode
{
    public:
                        /**
                         * @brief Default constructor
                         */
                        JSONNode() = default;

                        /**
                         * @brief Virtual destructor
                         */
        virtual         ~JSONNode() = default;
};

/**
 * @class JSONString
 * @brief Represents a JSON string value
 *
 * Implements a JSON string as a std::string.
 */
class JSONString: public JSONNode
{
    public:
                        /**
                         * @brief Default constructor
                         */
                        JSONString() = default;

                        /**
                         * @brief Constructor with string value
                         * @param val The string value
                         */
                        JSONString(const std::string &val) : string(val)
                        {
                        };

                        /**
                         * @brief Destructor
                         */
		virtual			~JSONString() = default;

		const std::string string;
};

/**
 * @class JSONNumber
 * @brief Represents a JSON numeric value or a boolean value.
 *
 * Handles integer, floating-point and boolean values with type conversion
 * capabilities between these formats. When the underlying value was a boolean
 * (that is, keyword 'true' or 'false'), the reported type for this is a
 * JSONTypeBoolean; otherwise this is reported as a JSONTypeNumber, and if
 * this was an integer, the method isIntegerValue() will return true
 */
class JSONNumber: public JSONNode
{
    public:
		enum Type
		{
			JSONNumberInteger,
			JSONNumberReal,
			JSONNumberBoolean
		};

                        /**
                         * @brief Constructor for integer value
                         * @param value Integer value to store
                         */
                        JSONNumber(int64_t value);

						/**
						 * @brief Constructor for all other integer types
						 */
						template<typename T,
								 std::enable_if_t<std::is_integral_v<T> &&
												  !std::is_same_v<T, bool>, int> = 0>
						JSONNumber(T v) : JSONNumber(static_cast<int64_t>(v)) {}

                        /**
                         * @brief Constructor for floating-point value
                         * @param value Double value to store
                         */
                        JSONNumber(double value);

                        /**
                         * @brief Constructor for boolean value
                         * @param value Boolean value to store
                         */
                        JSONNumber(bool value);

                        /**
                         * @brief Destructor
                         */
                        ~JSONNumber() = default;

                        /**
                         * @brief Checks if the stored value is an integer
                         * @return true if value is stored as an integer, false otherwise
                         */
        Type            getType() const
					        {
						        return type;
					        }

                        /**
                         * @brief Get the value as an integer
                         * @return The value converted to int64_t
                         */
        int64_t         intValue() const;

                        /**
                         * @brief Get the value as a floating-point number
                         * @return The value converted to double
                         */
        double          realValue() const;

                        /**
                         * @brief Get the value as a boolean
                         * @return The value converted to bool
                         */
        bool            boolValue() const;

                        /**
                         * @brief Get the value as a string
                         * @return The value converted to string
                         */
        std::string     stringValue() const;

    private:
		Type			type;
        union {
            bool        bvalue;     ///< Boolean value storage
            int64_t     ivalue;     ///< Integer value storage
            double      rvalue;     ///< Real (floating-point) value storage
        } u;            ///< Union for efficient storage of different value types
};

/**
 * @class JSONNull
 * @brief Represents a JSON null value
 *
 * Special class for the JSON null type.
 */
class JSONNull: public JSONNode
{
    public:
                        /**
                         * @brief Default constructor
                         */
                        JSONNull() = default;

                        /**
                         * @brief Destructor
                         */
                        ~JSONNull() = default;
};


/**
 * @class JSONObject
 * @brief Represents a JSON object (collection of key-value pairs)
 *
 * Implements a JSON object as a map of string keys to JSONNode values.
 * Inherits std::map functionality to store and access child nodes.
 */
class JSONObject: public JSONNode
{
	public:
		/**
		 * @brief Default constructor
		 */
		JSONObject() = default;

		/**
		 * @brief Destructor
		 */
		virtual			~JSONObject() = default;

		std::map<std::string, std::shared_ptr<const JSONNode>> map;
};

/**
 * @class JSONArray
 * @brief Represents a JSON array (ordered collection of values)
 *
 * Implements a JSON array as a vector of JSONNode pointers.
 * Inherits std::vector functionality to store and access elements.
 */
class JSONArray: public JSONNode
{
	public:
		/**
		 * @brief Default constructor
		 */
		JSONArray() = default;

		/**
		 * @brief Destructor
		 */
		virtual			~JSONArray() = default;

		std::vector<std::shared_ptr<const JSONNode>> array;
};

}

#endif //JSONDATA_H
