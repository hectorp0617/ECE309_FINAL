// src/policy/policies.cpp — YOU IMPLEMENT. Spec §5.2.

#include "policy/policies.h"

#include <utility>

AllowlistPolicy::AllowlistPolicy(const std::vector<std::string>& programs)
    : programs_(programs.begin(), programs.end()) {


}


Decision AllowlistPolicy::evaluate(const CommandRequest& req) {

    //if req.program is in programs_, return Decision::allow(...), else Decision::deny(...)
    const std::string& program = req.program;
    if (programs_.count(program) > 0) {
        return Decision::allow("'" + program + "' is on the allowlist", name());
    } else {
        return Decision::deny("'" + program + "' is not on the allowlist", name());
    }
}

ArgumentPatternPolicy::ArgumentPatternPolicy(std::vector<std::string> patterns)
    : patterns_(std::move(patterns)) {}

Decision ArgumentPatternPolicy::evaluate(const CommandRequest& req) {

    const std::string& command_line = req.command_line();

    //check if any of the patterns are found in the command line, If so, return a deny decision with the reason. Otherwise, return an allow decisio
    for (const std::string& pattern : patterns_) {
        if (pattern.empty()) {
            continue; // skip empty patterns
        }
        if (command_line.find(pattern) != std::string::npos) {
            return Decision::deny("'" + pattern + "' found in command line", name());
        }
    }
    return Decision::allow("no patterns found in command line", name());
}


ConfirmPolicy::ConfirmPolicy(const std::vector<std::string>& programs)
    : programs_(programs.begin(), programs.end()) {}





Decision ConfirmPolicy::evaluate(const CommandRequest& req) {
    // TODO: Decision::ask(...) for listed programs, Decision::allow(...) otherwise.

    if (programs_.count(req.program) > 0) {
        return Decision::ask("'" + req.program + "' requires confirmation", name());
    } else {
        return Decision::allow("'" + req.program + "' does not require confirmation", name());
    }
}





RateLimitPolicy::RateLimitPolicy(std::size_t max_commands, double window_seconds, const Clock& clock)
    : max_(max_commands), window_(window_seconds), clock_(clock) {}

Decision RateLimitPolicy::evaluate(const CommandRequest& req) {
    // TODO: drop timestamps that left the window, then decide.
    // Clues, in order:
    //  1. now = clock_.now_seconds().

    (void)req;  // silence unused warning until you implement
    double now = clock_.now_seconds();

    //  2. While the queue is NOT empty and its front timestamp has left the
    //     window, pop it. A timestamp s is still INSIDE when now - s < window_,
    //     so it has left when now - s >= window_ (exactly window_ seconds old
    //     counts as gone). Calling front() on an empty queue is undefined
    //     behavior (UBSan says "misaligned address"): check empty() first.

    while (!times_.empty() && (now - times_.front() >= window_)) {
        times_.pop();
    }

    //  3. If the queue already holds max_ timestamps: Deny, and do NOT push.

    if (times_.size() >= max_) {
        return Decision::deny("rate limit exceeded", name());
    }

    //  4. Otherwise push(now) and Allow. Only allowed requests are recorded.

    times_.push(now);

    return Decision::allow("within rate limit", name());
}

std::size_t RateLimitPolicy::tracked() const noexcept { return times_.size(); }
