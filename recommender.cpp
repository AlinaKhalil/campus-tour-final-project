#include <fstream>
#include <cctype>
#include "recommender.h"
#include "utils.h"
using namespace std;

int Recommender::loadKeywords(const string& file)
{
    ifstream in(file.c_str());

    if (!in)
        return -1;

    string line;
    int loaded = 0;

    while (getline(in, line))
    {
        line = Utils::trim(line);

        if (line == "" || line[0] == '#')
            continue;

        string parts[3];
        int n = Utils::split(line, '|', parts, 3);

        if (n != 2)
            continue;

        string keyword = Utils::toLower(Utils::trim(parts[0]));
        TagList* t = keywordToTags.search(keyword);

        if (t == nullptr)
        {
            t = new TagList;
            keywordToTags.insert(keyword, t);
        }

        if (t->count < 5)
        {
            t->tags[t->count] = Utils::trim(parts[1]);
            t->count++;
        }

        loaded++;
    }

    return loaded;
}

int Recommender::loadPopularity(const string& file)
{
    ifstream in(file.c_str());

    if (!in)
        return -1;

    string line;
    int loaded = 0;

    while (getline(in, line))
    {
        line = Utils::trim(line);

        if (line == "")
            continue;

        string parts[5];
        int n = Utils::split(line, '|', parts, 5);

        if (n != 4)
            continue;

        int* times = popularity.search(parts[3]);

        if (times == nullptr)
        {
            times = new int(0);
            popularity.insert(parts[3], times);
        }

        (*times)++;
        loaded++;
    }

    return loaded;
}

int Recommender::parseNeed(const string& text, string tags[], int maxTags) const
{
    string lower = Utils::toLower(text);
    string word = "";
    int n = 0;

    for (int i = 0; i <= (int)lower.length(); i++)
    {
        if (i < (int)lower.length() && isalnum((unsigned char)lower[i]))
        {
            word = word + lower[i];
        }
        else if (word != "")
        {
            TagList* t = keywordToTags.search(word);

            if (t != nullptr)
            {
                for (int j = 0; j < t->count && n < maxTags; j++)
                {
                    bool alreadyThere = false;

                    for (int k = 0; k < n; k++)
                    {
                        if (tags[k] == t->tags[j])
                            alreadyThere = true;
                    }

                    if (!alreadyThere)
                    {
                        tags[n] = t->tags[j];
                        n++;
                    }
                }
            }

            word = "";
        }
    }

    return n;
}

int Recommender::scoreFacility(const Facility* f, int hops, int tagMatches) const
{
    int timesChosen = 0;
    int* p = popularity.search(f->getId());

    if (p != nullptr)
        timesChosen = *p;

    if (timesChosen > 10)
        timesChosen = 10;

    return 100 - 10 * hops - f->occupancyPercent() / 2 + 5 * tagMatches + timesChosen;
}

void Recommender::sortByScore(Recommendation a[], int n)
{
    for (int i = 1; i < n; i++)
    {
        Recommendation key = a[i];
        int j = i - 1;

        while (j >= 0 && a[j].score < key.score)
        {
            a[j + 1] = a[j];
            j--;
        }

        a[j + 1] = key;
    }
}

// How a recommendation is made:
// 1. Turn the sentence into tags ("quiet place for my quiz" -> QUIET_STUDY).
// 2. Collect every facility that has at least one of those tags (no duplicates).
// 3. Throw away facilities that are closed right now or already full.
// 4. For each one, BFS from the user's place gives the number of stops (hops) and metres.
// 5. score = 100 - 10*hops - occupancy%/2 + 5*tagMatches + min(timesChosen, 10)
//    so closer, emptier, better matching and more popular places score higher.
// 6. Sort by score (highest first) and give back the best k.
int Recommender::recommend(int userLoc, const string& need, Recommendation out[], int k)
{
    string tags[10];
    int tagCount = parseNeed(need, tags, 10);

    if (tagCount == 0)
        return 0;

    Facility* candidates[MAX_FAC];
    int candidateCount = 0;

    for (int t = 0; t < tagCount; t++)
    {
        Facility* found[MAX_FAC];
        int foundCount = facilities.getByTag(tags[t], found, MAX_FAC);

        for (int i = 0; i < foundCount; i++)
        {
            bool alreadyThere = false;

            for (int j = 0; j < candidateCount; j++)
            {
                if (candidates[j] == found[i])
                    alreadyThere = true;
            }

            if (!alreadyThere && candidateCount < MAX_FAC)
            {
                candidates[candidateCount] = found[i];
                candidateCount++;
            }
        }
    }

    Recommendation all[MAX_FAC];
    int allCount = 0;
    int now = Utils::nowMinutesOfDay();

    for (int i = 0; i < candidateCount; i++)
    {
        Facility* f = candidates[i];

        if (!f->isOpenAt(now) || f->isFull())
            continue;

        int path[MAX_LOC];
        int pathLen = 0;

        if (!graph.bfsShortestPath(userLoc, f->getLocationId(), path, pathLen))
            continue;

        int matches = 0;

        for (int t = 0; t < tagCount; t++)
        {
            if (f->hasTag(tags[t]))
                matches++;
        }

        all[allCount].facility = f;
        all[allCount].hops = pathLen - 1;
        all[allCount].metres = graph.pathDistance(path, pathLen);
        all[allCount].tagMatches = matches;
        all[allCount].score = scoreFacility(f, pathLen - 1, matches);
        allCount++;
    }

    sortByScore(all, allCount);

    int n = 0;

    while (n < allCount && n < k)
    {
        out[n] = all[n];
        n++;
    }

    return n;
}

string Recommender::explain(const Recommendation& r) const
{
    string stops = " stops";
    if (r.hops == 1)
        stops = " stop";

    return r.facility->getName() + " - " + to_string(r.hops) + stops + " (" +
           to_string(r.metres) + " m, ~" + to_string((r.metres + 79) / 80) + " min), " +
           to_string(r.facility->occupancyPercent()) + "% full, open till " +
           Utils::minutesToTime(r.facility->getCloseMin());
}

void Recommender::logQuery(const string& file, const string& roll,
                           const string& need, const string& facId)
{
    ofstream out(file.c_str(), ios::app);
    out << Utils::nowDateTime() << "|" << roll << "|" << need << "|" << facId << endl;

    int* times = popularity.search(facId);

    if (times == nullptr)
    {
        times = new int(0);
        popularity.insert(facId, times);
    }

    (*times)++;
}
