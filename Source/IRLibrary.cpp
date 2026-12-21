#include "IRLibrary.h"

IRLibrary::IRLibrary() : juce::Thread ("IRBlend Library Scan")
{
    juce::PropertiesFile::Options o;
    o.applicationName     = "IRBlendStudio";
    o.folderName          = "IRBlendStudio";
    o.filenameSuffix      = ".settings";
    o.osxLibrarySubFolder = "Application Support";
    props = std::make_unique<juce::PropertiesFile> (o);

    juce::StringArray favs;
    favs.addTokens (props->getValue ("favourites"), "\n", {});
    for (auto& f : favs) if (f.isNotEmpty()) favourites.insert (f);

    recent.addTokens (props->getValue ("recent"), "\n", {});
    recent.removeEmptyStrings();

    root = juce::File (props->getValue ("libraryFolder"));
    // Kein Scan hier! Erst wenn die Oberfläche geöffnet wird (ensureScanned).
}

IRLibrary::~IRLibrary()
{
    stopThread (4000);
    save();
}

void IRLibrary::save()
{
    juce::StringArray favs;
    for (auto& f : favourites) favs.add (f);
    props->setValue ("favourites", favs.joinIntoString ("\n"));
    props->setValue ("recent", recent.joinIntoString ("\n"));
    props->setValue ("libraryFolder", root.getFullPathName());
    props->saveIfNeeded();
}

void IRLibrary::setRootFolder (const juce::File& folder)
{
    root = folder;
    save();
    rescan();
}

void IRLibrary::ensureScanned()
{
    if (! scanRequested)
        rescan();
}

void IRLibrary::rescan()
{
    scanRequested = true;
    stopThread (4000);
    {
        const juce::ScopedLock sl (lock);
        entries.clear();
    }
    hashed = false;
    ++version;

    if (! root.isDirectory()) return;
    scanRoot = root;
    scanning = true;
    startThread (juce::Thread::Priority::low);
}

int IRLibrary::size() const
{
    const juce::ScopedLock sl (lock);
    return (int) entries.size();
}

void IRLibrary::publish (std::vector<Entry>&& list, bool withHashes)
{
    {
        const juce::ScopedLock sl (lock);
        entries = std::move (list);
    }
    hashed = withHashes;
    ++version;
}

void IRLibrary::run()
{
    std::vector<Entry> list;
    int counter = 0;

    // Phase 1: Dateien auflisten (schnell)
    for (const auto& it : juce::RangedDirectoryIterator (scanRoot, true, "*.wav;*.aif;*.aiff;*.WAV;*.AIF;*.AIFF", juce::File::findFiles))
    {
        if (threadShouldExit()) { scanning = false; return; }
        const auto f = it.getFile();
        Entry e;
        e.file = f;
        e.name = f.getFileNameWithoutExtension();
        e.subFolder = f.getParentDirectory().getRelativePathFrom (scanRoot);
        if (e.subFolder == ".") e.subFolder = {};
        list.push_back (std::move (e));

        if (++counter % 5000 == 0)  // Zwischenstand anzeigen
            publish (std::vector<Entry> (list), false);
    }

    std::sort (list.begin(), list.end(), [] (const Entry& a, const Entry& b)
    {
        const int c = a.subFolder.compareNatural (b.subFolder);
        return c != 0 ? c < 0 : a.name.compareNatural (b.name) < 0;
    });
    publish (std::vector<Entry> (list), false);
    scanning = false;

    // Phase 2: Prüfsummen für "Duplikate ausblenden" (Größe + MD5 der ersten 256 KB)
    juce::HeapBlock<char> buf (256 * 1024);
    for (auto& e : list)
    {
        if (threadShouldExit()) return;
        juce::FileInputStream in (e.file);
        if (! in.openedOk()) continue;
        const auto n = in.read (buf.get(), 256 * 1024);
        if (n <= 0) continue;
        e.hash = juce::String (in.getTotalLength()) + ":" + juce::MD5 (buf.get(), (size_t) n).toHexString();
    }
    publish (std::move (list), true);
}

std::vector<IRLibrary::Entry> IRLibrary::getFiltered (const juce::String& search, Filter filter, bool hideDuplicates) const
{
    juce::StringArray words;
    words.addTokens (search.trim(), " ", {});
    words.removeEmptyStrings();

    std::vector<Entry> src;
    {
        const juce::ScopedLock sl (lock);
        if (filter == Filter::recent)
        {
            std::map<juce::String, size_t> index;
            for (size_t i = 0; i < entries.size(); ++i) index[entries[i].file.getFullPathName()] = i;
            for (const auto& p : recent)
                if (auto it = index.find (p); it != index.end())
                    src.push_back (entries[it->second]);
        }
        else
        {
            src = entries;
        }
    }

    std::vector<Entry> result;
    std::set<juce::String> seen;
    for (auto& e : src)
    {
        if (filter == Filter::favourites && ! isFavourite (e.file)) continue;

        bool match = true;
        if (! words.isEmpty())
        {
            const auto hay = e.subFolder + " " + e.name;
            for (const auto& w : words)
                if (! hay.containsIgnoreCase (w)) { match = false; break; }
        }
        if (! match) continue;

        if (hideDuplicates && e.hash.isNotEmpty())
        {
            if (seen.count (e.hash) > 0) continue;
            seen.insert (e.hash);
        }
        result.push_back (std::move (e));
    }
    return result;
}

void IRLibrary::toggleFavourite (const juce::File& f)
{
    const auto p = f.getFullPathName();
    if (favourites.count (p) > 0) favourites.erase (p);
    else                          favourites.insert (p);
    save();
}

void IRLibrary::addRecent (const juce::File& f)
{
    const auto p = f.getFullPathName();
    recent.removeString (p);
    recent.insert (0, p);
    while (recent.size() > 50) recent.remove (recent.size() - 1);
    save();
}
