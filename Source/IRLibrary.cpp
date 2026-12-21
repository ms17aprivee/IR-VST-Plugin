#include "IRLibrary.h"

IRLibrary::IRLibrary()
{
    juce::PropertiesFile::Options o;
    o.applicationName     = "IRBlendStudio";
    o.folderName          = "IRBlendStudio";
    o.filenameSuffix      = ".settings";
    o.osxLibrarySubFolder = "Application Support";
    props = std::make_unique<juce::PropertiesFile> (o);

    favourites.addTokens (props->getValue ("favourites"), "\n", {});
    recent.addTokens (props->getValue ("recent"), "\n", {});
    favourites.removeEmptyStrings();
    recent.removeEmptyStrings();

    const juce::File saved (props->getValue ("libraryFolder"));
    if (saved.isDirectory())
    {
        root = saved;
        rescan();
    }
}

IRLibrary::~IRLibrary() { save(); }

void IRLibrary::save()
{
    props->setValue ("favourites", favourites.joinIntoString ("\n"));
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

void IRLibrary::rescan()
{
    entries.clear();
    if (! root.isDirectory()) return;

    for (const auto& it : juce::RangedDirectoryIterator (root, true, "*.wav;*.aif;*.aiff;*.WAV;*.AIF;*.AIFF",
                                                         juce::File::findFiles))
    {
        const auto f = it.getFile();
        Entry e;
        e.file = f;
        e.name = f.getFileNameWithoutExtension();
        e.subFolder = f.getParentDirectory().getRelativePathFrom (root);
        if (e.subFolder == ".") e.subFolder = {};

        // Hash für Duplikaterkennung (IRs sind klein; große Dateien überspringen)
        if (it.getFileSize() < 8 * 1024 * 1024)
            e.hash = juce::MD5 (f).toHexString();

        entries.push_back (std::move (e));
    }

    std::sort (entries.begin(), entries.end(), [] (const Entry& a, const Entry& b)
    {
        const int c = a.subFolder.compareNatural (b.subFolder);
        return c != 0 ? c < 0 : a.name.compareNatural (b.name) < 0;
    });
}

std::vector<int> IRLibrary::getFiltered (const juce::String& search, Filter filter, bool hideDuplicates) const
{
    std::vector<int> out;
    std::set<juce::String> seen;
    juce::StringArray words;
    words.addTokens (search.trim(), " ", {});
    words.removeEmptyStrings();

    if (filter == Filter::recent)
    {
        // Reihenfolge = zuletzt benutzt zuerst
        for (const auto& path : recent)
            for (int i = 0; i < size(); ++i)
                if (entries[(size_t) i].file.getFullPathName() == path) { out.push_back (i); break; }
    }
    else
    {
        for (int i = 0; i < size(); ++i) out.push_back (i);
    }

    std::vector<int> result;
    for (int i : out)
    {
        const auto& e = entries[(size_t) i];
        if (filter == Filter::favourites && ! isFavourite (e.file)) continue;

        bool match = true;
        const auto hay = e.subFolder + " " + e.name;
        for (const auto& w : words)
            if (! hay.containsIgnoreCase (w)) { match = false; break; }
        if (! match) continue;

        if (hideDuplicates && e.hash.isNotEmpty())
        {
            if (seen.count (e.hash) > 0) continue;
            seen.insert (e.hash);
        }
        result.push_back (i);
    }
    return result;
}

void IRLibrary::toggleFavourite (const juce::File& f)
{
    const auto p = f.getFullPathName();
    if (favourites.contains (p)) favourites.removeString (p);
    else                         favourites.add (p);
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
