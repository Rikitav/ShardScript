#pragma once

namespace shard::interpreter
{
	/// <summary>
	/// Moves the console caret to the start of the next line when the current line already
	/// holds output, so the next prompt is not drawn after a value printed without a newline.
	/// </summary>
	void move_to_new_line_if_needed();
}