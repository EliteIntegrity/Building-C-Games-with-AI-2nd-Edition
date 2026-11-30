// The recording sound, as RecordingSound.h gives it.
#include "RecordingSound.h"

namespace sound
{

void RecordingSound::play(Cue cue)
{
    Request request;
    request.kind = RequestKind::Play;
    request.place = requests_.size();
    request.cue = cue;
    requests_.push_back(request);
}

void RecordingSound::setMood(const Mood& next)
{
    Request request;
    request.kind = RequestKind::Mood;
    request.place = requests_.size();
    request.mood = next;
    requests_.push_back(request);
}

const std::vector<Request>& RecordingSound::requests() const
{
    return requests_;
}

std::vector<Request> RecordingSound::requestsOf(RequestKind kind) const
{
    std::vector<Request> found;
    for (const Request& request : requests_)
    {
        if (request.kind == kind)
        {
            found.push_back(request);
        }
    }
    return found;
}

std::vector<Cue> RecordingSound::played() const
{
    std::vector<Cue> cues;
    for (const Request& request : requestsOf(RequestKind::Play))
    {
        cues.push_back(request.cue);
    }
    return cues;
}

int RecordingSound::timesPlayed(Cue cue) const
{
    int times = 0;
    for (const Cue each : played())
    {
        if (each == cue)
        {
            ++times;
        }
    }
    return times;
}

std::vector<Mood> RecordingSound::moods() const
{
    std::vector<Mood> found;
    for (const Request& request : requestsOf(RequestKind::Mood))
    {
        found.push_back(request.mood);
    }
    return found;
}

std::optional<Mood> RecordingSound::mood() const
{
    for (auto request = requests_.rbegin(); request != requests_.rend();
         ++request)
    {
        if (request->kind == RequestKind::Mood)
        {
            return request->mood;
        }
    }
    return std::nullopt;
}

void RecordingSound::clear()
{
    requests_.clear();
}

}
