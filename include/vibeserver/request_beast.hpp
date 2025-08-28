#pragma once

#include <boost/beast/http.hpp>

#include "vibeserver/request.hpp"

namespace vibe
{

/**
 * @brief Converts a vibeserver HttpMethod to a Boost.Beast HTTP verb
 * @param method The vibeserver HttpMethod to convert
 * @return The corresponding Boost.Beast HTTP verb
 */
boost::beast::http::verb toBeastVerb(HttpMethod method);

/**
 * @brief Converts a Boost.Beast HTTP verb to a vibeserver HttpMethod
 * @param verb The Boost.Beast HTTP verb to convert
 * @return The corresponding vibeserver HttpMethod
 */
HttpMethod toHttpMethod(boost::beast::http::verb verb);

}  // namespace vibe
