#include <iostream>
#include <string>
#include <stack>
#include <unordered_map>
#include <unordered_set>
#include <vector>
#include <algorithm>

using namespace std;

// SONG STRUCTURE
struct Song {
    string id, title, artist;
    int duration; // seconds
    Song(string _id, string _title, string _artist, int _duration)
        : id(_id), title(_title), artist(_artist), duration(_duration) {}
};

// PLAYLIST MODULE
class SongNode {
public:
    Song* song;
    SongNode* prev;
    SongNode* next;
    SongNode(Song* s) : song(s), prev(nullptr), next(nullptr) {}

    // Removed deletion to prevent double free
    ~SongNode() {}
};

class Playlist {
    SongNode* head;
    SongNode* tail;

public:
    Playlist() : head(nullptr), tail(nullptr) {}

    ~Playlist() {
        SongNode* curr = head;
        while (curr) {
            SongNode* next = curr->next;
            delete curr;  // Only delete the node, not the Song*
            curr = next;
        }
    }

    void add_song(Song* song) {
        auto* node = new SongNode(song);
        if (!tail) head = tail = node;
        else {
            tail->next = node;
            node->prev = tail;
            tail = node;
        }
    }

    void delete_song(int index) {
        SongNode* curr = head;
        for (int i = 0; curr && i < index; ++i) curr = curr->next;
        if (!curr) return;

        if (curr->prev) curr->prev->next = curr->next;
        else head = curr->next;

        if (curr->next) curr->next->prev = curr->prev;
        else tail = curr->prev;

        delete curr;  // Only delete the node
    }

    void move_song(int from, int to) {
        if (from == to) return;
        SongNode* curr = head;
        for (int i = 0; curr && i < from; ++i) curr = curr->next;
        if (!curr) return;

        Song* movingSong = curr->song;
        delete_song(from);
        insert_song_at(movingSong, to);
    }

    void insert_song_at(Song* song, int index) {
        auto* node = new SongNode(song);
        if (index == 0) {
            node->next = head;
            if (head) head->prev = node;
            head = node;
            if (!tail) tail = node;
            return;
        }

        SongNode* curr = head;
        for (int i = 0; curr && i < index - 1; ++i) curr = curr->next;
        if (!curr) return;

        node->next = curr->next;
        node->prev = curr;
        if (curr->next) curr->next->prev = node;
        curr->next = node;
        if (!node->next) tail = node;
    }

    void reverse_playlist() {
        SongNode* curr = head;
        SongNode* temp = nullptr;
        while (curr) {
            temp = curr->prev;
            curr->prev = curr->next;
            curr->next = temp;
            curr = curr->prev;
        }
        if (temp) head = temp->prev;
    }

    vector<Song*> get_songs() const {
        vector<Song*> result;
        for (SongNode* curr = head; curr; curr = curr->next)
            result.push_back(curr->song);
        return result;
    }
};

// PLAYBACK HISTORY
class PlaybackHistory {
    stack<Song*> history;
public:
    void play(Song* song) { history.push(song); }

    Song* undo_last_play() {
        if (history.empty()) return nullptr;
        Song* last = history.top(); history.pop();
        return last;
    }

    vector<Song*> get_recent_history(int n) {
        vector<Song*> recent;
        stack<Song*> temp = history;
        vector<Song*> reversed;
        while (!temp.empty()) {
            reversed.push_back(temp.top());
            temp.pop();
        }
        int count = min(n, (int)reversed.size());
        for (int i = reversed.size() - count; i < reversed.size(); ++i)
            recent.push_back(reversed[i]);
        return recent;
    }
};

// RATING TREE
class RatingNode {
public:
    int rating;
    vector<Song*> songs;
    RatingNode* left;
    RatingNode* right;

    RatingNode(int r) : rating(r), left(nullptr), right(nullptr) {}
    ~RatingNode() {
        delete left;
        delete right;
    }
};

class RatingTree {
    RatingNode* root = nullptr;

    RatingNode* insert(RatingNode* node, Song* song, int rating) {
        if (!node) {
            RatingNode* newNode = new RatingNode(rating);
            newNode->songs.push_back(song);
            return newNode;
        }
        if (rating == node->rating) node->songs.push_back(song);
        else if (rating < node->rating) node->left = insert(node->left, song, rating);
        else node->right = insert(node->right, song, rating);
        return node;
    }

    RatingNode* search(RatingNode* node, int rating) const {
        if (!node) return nullptr;
        if (rating == node->rating) return node;
        return rating < node->rating ? search(node->left, rating) : search(node->right, rating);
    }

    void delete_song_helper(RatingNode* node, const string& song_id) {
        if (!node) return;
        auto& vec = node->songs;
        vec.erase(remove_if(vec.begin(), vec.end(),
                            [&](Song* s) { return s->id == song_id; }),
                  vec.end());
        delete_song_helper(node->left, song_id);
        delete_song_helper(node->right, song_id);
    }

public:
    void insert_song(Song* song, int rating) {
        root = insert(root, song, rating);
    }

    void delete_song(const string& song_id) {
        delete_song_helper(root, song_id);
    }

    vector<Song*> search_by_rating(int rating) const {
        RatingNode* node = search(root, rating);
        return node ? node->songs : vector<Song*>();
    }
};

// HASHMAP LOOKUP
class SongLibrary {
    unordered_map<string, Song*> by_id, by_title;
public:
    void add(Song* song) {
        by_id[song->id] = song;
        by_title[song->title] = song;
    }

    void remove(const string& id) {
        auto it = by_id.find(id);
        if (it != by_id.end()) {
            by_title.erase(it->second->title);
            by_id.erase(it);
        }
    }

    Song* get_by_id(const string& id) const {
        auto it = by_id.find(id);
        return it != by_id.end() ? it->second : nullptr;
    }

    Song* get_by_title(const string& title) const {
        auto it = by_title.find(title);
        return it != by_title.end() ? it->second : nullptr;
    }
};

// MERGE SORT
void merge_sort(vector<Song*>& arr, int key) {
    if (arr.size() <= 1) return;
    int mid = arr.size() / 2;
    vector<Song*> left(arr.begin(), arr.begin() + mid);
    vector<Song*> right(arr.begin() + mid, arr.end());
    merge_sort(left, key);
    merge_sort(right, key);

    arr.clear();
    auto comp = [&](Song* a, Song* b) {
        if (key == 0) return a->title < b->title;
        return a->duration < b->duration;
    };

    size_t i = 0, j = 0;
    while (i < left.size() && j < right.size())
        arr.push_back(comp(left[i], right[j]) ? left[i++] : right[j++]);
    while (i < left.size()) arr.push_back(left[i++]);
    while (j < right.size()) arr.push_back(right[j++]);
}

// DASHBOARD
class Dashboard {
    Playlist* playlist;
    PlaybackHistory* history;
    RatingTree* ratingTree;
public:
    Dashboard(Playlist* p, PlaybackHistory* h, RatingTree* r) : playlist(p), history(h), ratingTree(r) {}

    void export_snapshot() {
        auto songs = playlist->get_songs();
        merge_sort(songs, 1);
        cout << "\nTop 5 Longest Songs:\n";
        for (int i = (int)songs.size() - 1; i >= max(0, (int)songs.size() - 5); i--)
            cout << songs[i]->title << " - " << songs[i]->duration << " sec\n";

        cout << "\nRecently Played Songs:\n";
        auto recent = history->get_recent_history(5);
        for (auto* s : recent)
            cout << s->title << "\n";

        cout << "\nSong Count by Rating:\n";
        for (int i = 1; i <= 5; ++i) {
            auto rated = ratingTree->search_by_rating(i);
            cout << i << " star: " << rated.size() << " song(s)\n";
        }
    }
};

// Track the list of Blocked Artists
unordered_set<string> blocked_artists;

// PLAY DURATION VISUALISER
void show_duration_summary(const Playlist& playlist) {
    auto songs = playlist.get_songs();
    if (songs.empty()) {
        cout << "Playlist is empty.\n";
        return;
    }
    int total = 0;
    Song* longest = songs[0];
    Song* shortest = songs[0];
    for (Song* s : songs) {
        total += s->duration;
        if (s->duration > longest->duration) longest = s;
        if (s->duration < shortest->duration) shortest = s;
    }
    cout << "\n=== Play Duration Summary ===\n";
    cout << "Total duration: " << total << " sec\n";
    cout << "Longest song: " << longest->title << " - " << longest->duration << " sec\n";
    cout << "Shortest song: " << shortest->title << " - " << shortest->duration << " sec\n";
}


// MENU DRIVEN PROGRAM
void display_menu() {
    cout << "\n=== PlayWise Music Playlist Menu ===\n";
    cout << "1. Add Song to Playlist\n";
    cout << "2. Delete Song from Playlist\n";
    cout << "3. Move Song in Playlist\n";
    cout << "4. Reverse Playlist\n";
    cout << "5. Play a Song\n";
    cout << "6. Undo Last Played Song\n";
    cout << "7. Rate a Song\n";
    cout << "8. Show Dashboard Snapshot\n";
    cout << "9. Block Artist\n";
    cout << "10. Show Play Duration Summary\n";
    cout << "11. Exit\n";
    cout << "Choose an option: ";
}

void run_music_player_menu() {
    Playlist playlist;
    PlaybackHistory history;
    RatingTree ratings;
    SongLibrary library;

    vector<Song*> songs; // Store pointers for cleanup

    // Sample songs
    songs.push_back(new Song("1", "Imagine", "Lennon", 180));
    songs.push_back(new Song("2", "Bohemian Rhapsody", "Queen", 354));
    songs.push_back(new Song("3", "Stairway to Heaven", "Led Zeppelin", 480));
    songs.push_back(new Song("4", "Hotel California", "Eagles", 390));
    songs.push_back(new Song("5", "Let It Be", "Beatles", 243));
    songs.push_back(new Song("6", "Hey Jude", "Beatles", 420));

    for (auto* song : songs) {
        library.add(song);
        ratings.insert_song(song, 3 + (stoi(song->id) % 3)); // Random rating for demo
    }

    int choice;
    do {
        display_menu();
        cin >> choice;
        cin.ignore(numeric_limits<streamsize>::max(), '\n');

        switch (choice) {
            case 1: {
                // string id, title, artist;
                // int duration;
                // cout << "Enter ID, Title, Artist, Duration: ";
                // cin >> id >> ws;
                // getline(cin, title);
                // getline(cin, artist);
                // cin >> duration;
                // if (blocked_artists.count(artist)) {
                //     cout << "Artist is blocked. Song not added.\n";
                //     break;
                // }
                // Song* s = new Song(id, title, artist, duration);
                // library.add(s);
                // playlist.add_song(s);
                // songs.push_back(s);
                // cout << "Song added.\n";
                // break;
                string title;
                cout << "Enter song title to add: ";
                getline(cin, title);
                Song* s = library.get_by_title(title);
                if (!s) {
                    cout << "Song not found in library.\n";
                    break;
                }
                if (blocked_artists.count(s->artist)) {
                    cout << "Artist is blocked. Cannot add song.\n";
                    break;
                }
                playlist.add_song(s);
                cout << "Song added to playlist.\n";
                break;
            }
            case 2: {
                int index;
                cout << "Enter index to delete: ";
                cin >> index;
                playlist.delete_song(index);
                cout << "Song deleted if index valid.\n";
                break;
            }
            case 3: {
                int from, to;
                cout << "Enter from index and to index: ";
                cin >> from >> to;
                playlist.move_song(from, to);
                break;
            }
            case 4:
                playlist.reverse_playlist();
                cout << "Playlist reversed.\n";
                break;
            case 5: {
                string id;
                cout << "Enter song ID to play: ";
                cin >> id;
                Song* s = library.get_by_id(id);
                if (s) {
                    if (blocked_artists.count(s->artist)) {
                        cout << "Artist is blocked. Cannot play this song.\n";
                    } else {
                        history.play(s);
                        cout << "Now playing: " << s->title << endl;
                    }
                } else cout << "Song not found.\n";
                break;
            }
            case 6: {
                Song* s = history.undo_last_play();
                if (s) {
                    playlist.add_song(s);
                    cout << "Undo last play: Re-added to playlist.\n";
                } else cout << "History empty.\n";
                break;
            }
            case 7: {
                string id;
                int rate;
                cout << "Enter song ID and rating (1-5): ";
                cin >> id >> rate;
                Song* s = library.get_by_id(id);
                if (s) ratings.insert_song(s, rate);
                else cout << "Song not found.\n";
                break;
            }
            case 8: {
                Dashboard dashboard(&playlist, &history, &ratings);
                dashboard.export_snapshot();
                break;
            }
            case 9: {
                string artist;
                cout << "Enter artist to block: ";
                getline(cin, artist);
                blocked_artists.insert(artist);
                cout << "Artist blocked successfully.\n";
                break;
            }
            case 10:
                show_duration_summary(playlist);
                break;
            case 11:
                cout << "Exiting...\n";
                break;
            default:
                cout << "Invalid option. Try again.\n";
        }
    } while (choice != 11);

    for (auto* song : songs) delete song;
}





int main() {

    run_music_player_menu();

    // Playlist playlist;
    // PlaybackHistory history;
    // RatingTree ratings;
    // SongLibrary library;

    // // SONG CREATION
    // Song* s1 = new Song("1", "Imagine", "Lennon", 180);
    // Song* s2 = new Song("2", "Bohemian Rhapsody", "Queen", 354);
    // Song* s3 = new Song("3", "Stairway to Heaven", "Led Zeppelin", 480);
    // Song* s4 = new Song("4", "Hotel California", "Eagles", 390);
    // Song* s5 = new Song("5", "Let It Be", "Beatles", 243);
    // Song* s6 = new Song("6", "Hey Jude", "Beatles", 420);

    // // LIBRARY & RATINGS
    // library.add(s1); library.add(s2); library.add(s3);
    // library.add(s4); library.add(s5); library.add(s6);

    // ratings.insert_song(s1, 5); ratings.insert_song(s2, 4);
    // ratings.insert_song(s3, 5); ratings.insert_song(s4, 3);
    // ratings.insert_song(s5, 4); ratings.insert_song(s6, 5);

    // // PLAYBACK HISTORY
    // history.play(s1); history.play(s2); history.play(s3);
    // history.play(s4); history.play(s5);

    // // UNDO last song (Let It Be) and re-add to playlist
    // Song* undone = history.undo_last_play();
    // if (undone) playlist.add_song(undone);

    // // ADD TO PLAYLIST
    // playlist.add_song(s1);
    // playlist.add_song(s2);
    // playlist.add_song(s3);
    // playlist.add_song(s4);
    // playlist.add_song(s6); // Note: s5 (Let It Be) already added via undo

    // // OPERATIONS
    // playlist.move_song(0, 2);     // Move first to third
    // playlist.delete_song(3);      // Delete song at index 3 (Hotel California)
    // library.remove("4");          // Sync deletion in library
    // ratings.delete_song("4");     // Sync deletion in ratings
    // playlist.reverse_playlist();  // Reverse order

    // // DASHBOARD SNAPSHOT
    // Dashboard dashboard(&playlist, &history, &ratings);
    // dashboard.export_snapshot();

    // MANUAL CLEANUP
    // delete s1;
    // delete s2;
    // delete s3;
    // delete s4;
    // delete s5;
    // delete s6;

    return 0;
}
