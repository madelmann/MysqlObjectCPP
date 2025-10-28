
// Header
#include "Utils.h"

// Library includes
#include <iostream>
#include <sstream>

// Project includes

// Namespace declarations


namespace Common {
namespace Utils {


bool toBool(const std::string& value)
{
	std::stringstream ss(value);
	bool v;
	ss >> v;

	return v;
}

double toDouble(const std::string& value)
{
	std::stringstream ss(value);
	double v;
	ss >> v;

	return v;
}

float toFloat(const std::string& value)
{
	std::stringstream ss(value);
	float v;
	ss >> v;

	return v;
}

int toInt(const std::string& value)
{
	std::stringstream ss(value);
	int v;
	ss >> v;

	return v;
}

size_t toUInt(const std::string& value)
{
	std::stringstream ss(value);
	size_t v;
	ss >> v;

	return v;
}

std::string prettify( std::string name )
{
	char ch;
	std::string result;
	bool upperCase = true;

	auto it = std::string::iterator( name.begin() );

	while ( it != name.end() && ( ch = (*++it) ) ) {
		if ( ch == '_' ) {
			upperCase = true;
			continue;
		}

		if ( upperCase ) {
			ch = std::toupper( ch );
			upperCase = false;
		}

		result += ch;
	}

	return result;
}

std::vector<std::string> split( const std::string& str, char delim )
{
    std::stringstream ss( str );
    std::string segment;
    std::vector<std::string> seglist;

    while( std::getline( ss, segment, delim ) )
    {
       seglist.push_back( segment );
    }

    return seglist;
}


}
}
