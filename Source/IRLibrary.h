#pragma once
#include <JuceHeader.h>

// IR-Bibliothek: Ordner-Scan, Suche, Favoriten, Zuletzt benutzt, Duplikate ausblenden.
// Favoriten/Recents/Ordner werden global (für alle Instanzen) gespeichert.
class IRLibrary
{
public:
    enum class Filter { all, favourites, recent };

    struct Entry
    {
        juce::File file;
        juce::String name, subFolder, hash;
    };

    IRLibrary();
    ~IRLibrary();

    void setRootFolder (const juce::File& folder);
    juce::File getRootFolder() const { return root; }
    void rescan();

    std::vector<int> getFiltered (const juce::String& search, Filter filter, bool hideDuplicates) const;
    const Entry& get (int index) const { return entries[(size_t) index]; }
    int size() const { return (int) entries.size(); }

    bool isFavourite (const juce::File& f) const { return favourites.contains (f.getFullPathName()); }
    void toggleFavourite (const juce::File& f);
    void addRecent (const juce::File& f);

private:
    void save();

    std::unique_ptr<juce::PropertiesFile> props;
    juce::File root;
    std::vector<Entry> entries;
    juce::StringArray favourites, recent;
};
