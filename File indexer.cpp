#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <unordered_map>
#include <algorithm>
#include <stdexcept>
#include <cctype>
#include <chrono>
#include <cmath>

using namespace std;

class BufferedFileReader {
private:
    ifstream file;
    size_t bufferSize;//size_t is unsigned. not used int because int may also not be able to store large file sizes
    vector<char> buffer;

public:
    BufferedFileReader(const string& filePath, size_t bufferKB);

    bool hasMore();

    string getNextChunk();
};

BufferedFileReader::BufferedFileReader(const string& filePath, size_t bufferKB) {
    bufferSize = bufferKB * 1024;
    buffer.resize(bufferSize);

    file.open(filePath, ios::in | ios::binary);

    if (!file) {
        throw runtime_error("Failed to open file");
    }
}

bool BufferedFileReader::hasMore() {
    return file && !file.eof();
}

string BufferedFileReader::getNextChunk() {
    file.read(buffer.data(), bufferSize);//read the file into buffer. equal to bufferSize

    streamsize bytesRead = file.gcount();//number of bytes actually read

    return string(buffer.data(), bytesRead);
}

class Tokenizer {
private:
    string leftover;

public:
    vector<string> processChunk(const string& chunk, bool isLastChunk);
};

vector<string> Tokenizer::processChunk(const string& chunk, bool isLastChunk) {
    vector<string> words;

    string data = leftover + chunk;
    leftover.clear();

    string currentWord;

    for (char c : data) {
        if (isalnum(c)) {
            currentWord += tolower(c);
        } else {
            if (!currentWord.empty()) {
                words.push_back(currentWord);
                currentWord.clear();
            }
        }
    }

    if (!currentWord.empty()) {
        if (isLastChunk) {
            words.push_back(currentWord);
        } else {
            leftover = currentWord;
        }
    }

    return words;
}

class WordIndex {
private:
    unordered_map<string, size_t> freq; // size_t because frequency won't be negative

public:
    // Overload 1: add a single word
    void addWord(const string& word);

    // Overload 2: add multiple words
    void addWord(const vector<string>& words);

    size_t getFrequency(const string& word) const;

    vector<pair<string, size_t>> getAllWords() const;
};

void WordIndex::addWord(const string& word) {
    freq[word]++;
}

void WordIndex::addWord(const vector<string>& words) {
    for (const string& w : words) {
        addWord(w);   // calls the single-word version
    }
}

size_t WordIndex::getFrequency(const string& word) const {
    auto it = freq.find(word);

    if (it == freq.end())
        return 0;

    return it->second;
}

vector<pair<string, size_t>> WordIndex::getAllWords() const {
    vector<pair<string, size_t>> result;

    for (const auto& entry : freq) {
        result.push_back(entry);
    }

    return result;
}

class VersionManager {
private:
    unordered_map<string, WordIndex> versions;

public:
    void addVersion(const string& name, const WordIndex& index);

    WordIndex& getVersion(const string& name);

    bool hasVersion(const string& name) const;
};

void VersionManager::addVersion(const string& name, const WordIndex& index) {
    versions[name] = index;
}

WordIndex& VersionManager::getVersion(const string& name) {
    if (!hasVersion(name)) {
        throw runtime_error("Version not found");
    }

    return versions[name];
}

bool VersionManager::hasVersion(const string& name) const {
    return versions.find(name) != versions.end();
}

template<typename T>
vector<pair<string,T>> getTopK(vector<pair<string,T>> data, int k) {

    sort(data.begin(), data.end(),
        [](const auto& a, const auto& b) {
            return a.second > b.second;
        });

    if (k < data.size())
        data.resize(k);

    return data;
}

class Query {
public:
    virtual void execute() = 0;
    virtual ~Query() {}
};

class WordQuery : public Query {
private:
    WordIndex& index;
    string word;
    string versionName;

public:
    WordQuery(WordIndex& idx, const string& w, const string& v)
        : index(idx), word(w), versionName(v) {
            transform(word.begin(), word.end(), word.begin(), ::tolower);
    }

    void execute() override {
        size_t freq = index.getFrequency(word);

        cout << "Version: " << versionName << endl;
        cout << "Word: " << word << endl;
        cout << "Frequency: " << freq << endl;
    }
};

class DiffQuery : public Query {
private:
    WordIndex& index1;
    WordIndex& index2;
    string word;
    string version1;
    string version2;

public:
    DiffQuery(WordIndex& i1, WordIndex& i2,
              const string& w,
              const string& v1,
              const string& v2)
        : index1(i1), index2(i2), word(w),
          version1(v1), version2(v2) {
            transform(word.begin(), word.end(), word.begin(), ::tolower);
    }

    void execute() override {
        size_t freq1 = index1.getFrequency(word);
        size_t freq2 = index2.getFrequency(word);

        cout << "Version1: " << version1 << endl;
        cout << "Version2: " << version2 << endl;
        cout << "Word: " << word << endl;
        cout << "Difference: " << abs((long long)freq1 - (long long)freq2) << endl;
    }
};

class TopKQuery : public Query {
private:
    WordIndex& index;
    int k;
    string versionName;

public:
    TopKQuery(WordIndex& idx, int topK, const string& v)
        : index(idx), k(topK), versionName(v) {}

    void execute() override {
        vector<pair<string,size_t>> words = index.getAllWords();

        auto topWords = getTopK(words, k);

        for (auto& p : topWords) {
            cout << p.first << " -> " << p.second << endl;
        }
    }
};

class CommandLineParser {
private:
    string file;
    string file1;
    string file2;
    string version;
    string version1;
    string version2;
    string queryType;
    string word;

    int bufferSize = 512;
    int topK = 0;

public:
    CommandLineParser(int argc, char* argv[]) {

        for (int i = 1; i < argc; i++) {

            string arg = argv[i];

            if (arg == "--file")
                file = argv[++i];

            else if (arg == "--file1")
                file1 = argv[++i];

            else if (arg == "--file2")
                file2 = argv[++i];

            else if (arg == "--version")
                version = argv[++i];

            else if (arg == "--version1")
                version1 = argv[++i];

            else if (arg == "--version2")
                version2 = argv[++i];

            else if (arg == "--buffer")
                bufferSize = stoi(argv[++i]);

            else if (arg == "--query")
                queryType = argv[++i];

            else if (arg == "--word")
                word = argv[++i];

            else if (arg == "--top")
                topK = stoi(argv[++i]);
        }

        if (bufferSize < 256 || bufferSize > 1024)
            throw runtime_error("Buffer size must be between 256 and 1024 KB");
    }

    string getFile() { return file; }
    string getFile1() { return file1; }
    string getFile2() { return file2; }

    string getVersion() { return version; }
    string getVersion1() { return version1; }
    string getVersion2() { return version2; }

    string getQueryType() { return queryType; }
    string getWord() { return word; }

    int getBuffer() { return bufferSize; }
    int getTopK() { return topK; }
};

int main(int argc, char* argv[]) {

    try {
        auto start = chrono::high_resolution_clock::now();

        CommandLineParser parser(argc, argv);

        VersionManager versionManager;

        auto buildIndex = [&](const string& filePath, const string& versionName) {

            BufferedFileReader reader(filePath, parser.getBuffer());
            Tokenizer tokenizer;
            WordIndex index;

            while (reader.hasMore()) {
                string chunk = reader.getNextChunk();
                vector<string> words = tokenizer.processChunk(chunk, false);
                index.addWord(words);
            }

            vector<string> lastWords = tokenizer.processChunk("", true);
            index.addWord(lastWords);

            versionManager.addVersion(versionName, index);
        };

        string queryType = parser.getQueryType();

        if (queryType == "word" || queryType == "top") {
            buildIndex(parser.getFile(), parser.getVersion());
        }

        if (queryType == "diff") {
            buildIndex(parser.getFile1(), parser.getVersion1());
            buildIndex(parser.getFile2(), parser.getVersion2());
        }

        Query* query = nullptr;

        if (queryType == "word") {
            WordIndex& idx = versionManager.getVersion(parser.getVersion());
            query = new WordQuery(idx, parser.getWord(), parser.getVersion());
        }

        else if (queryType == "top") {
            WordIndex& idx = versionManager.getVersion(parser.getVersion());
            query = new TopKQuery(idx, parser.getTopK(), parser.getVersion());
        }

        else if (queryType == "diff") {
            WordIndex& idx1 = versionManager.getVersion(parser.getVersion1());
            WordIndex& idx2 = versionManager.getVersion(parser.getVersion2());

            query = new DiffQuery(idx1, idx2,
                                  parser.getWord(),
                                  parser.getVersion1(),
                                  parser.getVersion2());
        }

        if (query) {
            query->execute();
            delete query;
        }

        auto end = chrono::high_resolution_clock::now();

        chrono::duration<double> elapsed = end - start;

        cout << "Buffer Size: " << parser.getBuffer() << " KB" << endl;
        cout << "Execution Time: " << elapsed.count() << " seconds" << endl;

    } catch (const exception& e) {

        cout << "Error: " << e.what() << endl;

    }

    return 0;
}