#pragma once
#include <JuceHeader.h>
#include <set>

// IR-Bibliothek: Ordner-Scan (im Hintergrund-Thread), Suche, Favoriten, Zuletzt benutzt, Duplikate ausblenden.
// Wird über juce::SharedResourcePointer von allen Plugin-Instanzen gemeinsam benutzt -> nur ein Scan pro Prozess.
// Favoriten/Recents/Ordner werden global gespeichert.
class IRLibrary : private juce::Thread
{
public:
    enum class Filter { all, favourites, recent };

    struct Entry
    {
        juce::File file;
        juce::String name, subFolder, hash;
    };

    IRLibrary();
    ~IRLibrary() override;

    void setRootFolder (const juce::File& folder);
    juce::File getRootFolder() const { return root; }

    void ensureScanned();   // startet den Scan beim ersten Öffnen der Oberfläche
    void rescan();          // Scan (neu) im Hintergrund starten

    bool isScanning() const      { return scanning.load(); }
    bool duplicatesReady() const { return hashed.load(); }
    int  getVersion() const      { return version.load(); }
    int  size() const;

    // Liefert eine Kopie der gefilterten Einträge (thread-sicher)
    std::vector<Entry> getFiltered (const juce::String& search, Filter filter, bool hideDuplicates) const;

    bool isFavourite (const juce::File& f) const { return favourites.count (f.getFullPathName()) > 0; }
    void toggleFavourite (const juce::File& f);
    void addRecent (const juce::File& f);

private:
    void run() override;
    void save();
    void publish (std::vector<Entry>&& list, bool withHashes);

    std::unique_ptr<juce::PropertiesFile> props;
    juce::File root, scanRoot;
    bool scanRequested = false;

    mutable juce::CriticalSection lock;
    std::vector<Entry> entries;

    std::atomic<bool> scanning { false }, hashed { false };
    std::atomic<int> version { 0 };

    std::set<juce::String> favourites;
    juce::StringArray recent;
};
