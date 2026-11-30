// Our own tests of the runner check, tests/CheckRunner.cmake, from Chapter
// 25, beside the contract's in contracts/Chapter25Tests.cpp: run with this
// build's runner on a copy of the records with no run's record, it says so
// on a line of its own, as it says every problem it finds.
#include <filesystem>  // std::filesystem, to take the run's record away
#include <string>      // std::string, for folders and what's said
#include "doctest/doctest.h"
#include "../contracts/Chapter25Helpers.h"

TEST_CASE("The runner check says a records folder has no run's record on "
          "one line of its own")
{
    // The golden records, but the run's, run-22, and with no run saved in
    // a browser, as copyRecords() leaves out
    const std::string records = freshFolder("records_no_run");
    copyRecords(records);
    std::filesystem::remove(records + "/run-22.txt");
    std::filesystem::remove(records + "/run-22.hash");

    const Checked checked = checkRecords(records);
    CAPTURE(checked.said);
    CHECK(failed(checked));
    CHECK(saidLine(checked, records + " has no run's record, whose first "
                            "line is \"run\", to replay to its hash"));
    CHECK(saidLine(checked, records + " has no run saved in a browser"));
}
