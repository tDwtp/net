
#ifndef _tracer_h_
#define _tracer_h_

#include <string>
#include <fstream>

struct tracer_t {
	tracer_t(std::string func_name, bool hide = false);
	~tracer_t();
	static void store(std::ofstream&&);
};

inline std::string func_name(const std::string& pretty) {
	const auto end = pretty.rfind('(');
	const auto begin = pretty.rfind(' ', end) + 1;
	return pretty.substr(begin, end - begin);
}
#define _TRACERT_FOO_ func_name(__PRETTY_FUNCTION__)
#define traced_call tracer_t _trace_(_TRACERT_FOO_)
#define hidden_call tracer_t _trace_(_TRACERT_FOO_, true)

#endif /* _tracer_h_ */

#if defined(tracer_cpp) && !defined(implement_tracer)
#define implement_tracer


#include <syncstream>
#include <thread>
#include <vector>

static std::string hexid() {
	const std::size_t size = sizeof(std::size_t) * 2;
	const char* digits = "0123456789ABCDEF";

	const std::thread::id id = std::this_thread::get_id();
	const std::size_t value = std::hash<std::thread::id>{}(id);

	std::string hex(size, '0');
	for (std::size_t i = 0; i < size; i++)
		hex[size - i - 1] = digits[ (value>>(4*i)) & 0x0F ];
	return hex;
}

std::ofstream perf_data;

thread_local std::vector<std::string> trace_stack;

tracer_t::tracer_t(std::string func_name, bool hide) {
	trace_stack.emplace_back(std::move(func_name));
	if (hide) return;

	std::osyncstream stream(perf_data);
	stream << hexid();
	for (std::string func : trace_stack)
		stream << ";" << func;
	stream << " 1" << std::endl;
}
tracer_t::~tracer_t() { trace_stack.pop_back(); }
void tracer_t::store(std::ofstream&& stream) { perf_data = std::move(stream); }

#endif /* tracer_cpp */
