#pragma once
#include <shard/Definitions.hpp>

#include <shard/pragmatic/SinkSet.hpp>

#include <gmt/Containers.hpp>

namespace shard
{
	// The retention summary of one method body. `parameters` holds one sink set
	// per explicit parameter (the receiver is not an element of the list, it is
	// the separate `receiver` set). `returnAliases` lists the values the result
	// may alias: THIS, PARAMETER(j), TOP, or none for a fresh object.
	//
	// A call site substitutes the names with the actual arguments, so a native
	// registration can declare the same structure without exposing a body.
	struct SinkSummary
	{
		bool computed = false;
		gmt::vector<SinkSet> parameters;
		SinkSet receiver;
		SinkSet returnAliases;
	};
}