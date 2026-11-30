// StatusPoints' points of each status, as Status.h says.
#include "Status.h"

namespace rules
{

int StatusPoints::operator[](Status status) const
{
    switch (status)
    {
    case Status::Might:
        return might;
    case Status::Footing:
        return footing;
    case Status::Bleed:
        return bleed;
    case Status::Shaken:
        return shaken;
    case Status::Exposed:
        return exposed;
    }
    return 0;
}

int& StatusPoints::operator[](Status status)
{
    switch (status)
    {
    case Status::Footing:
        return footing;
    case Status::Bleed:
        return bleed;
    case Status::Shaken:
        return shaken;
    case Status::Exposed:
        return exposed;
    case Status::Might:
        break;
    }

    // Might, and any value no Status has, which the rules never make
    return might;
}

}
