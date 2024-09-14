struct PairHash {
    template<class T1, class T2>
    std::size_t operator() (const std::pair<T1,T2>& pair) const {
        auto h1 = std::hash<T1>{}(pair.first);
        auto h2 = std::hash<T2>{}(pair.second);
        return h1 ^ (h2 << 1);
    }
};

class PhysicsObject;
struct CollisionResult;
class ContactResolver;
struct ContactPoint;

class ContactManifold {
    public:
        ContactManifold();
        std::vector<ContactPoint*> contacts;
        int numContacts = 0;
        int maxContacts = 4;
        PhysicsObject* bodyA;
        PhysicsObject* bodyB;

        std::size_t hash() const;
        bool operator==(const ContactManifold& other) const;
        ContactManifold(ContactManifold&& other) noexcept = default;
        ContactManifold& operator=(ContactManifold&& other) noexcept;

        void update(const CollisionResult* result, ContactResolver contactResolver);
        bool contactsStillValid(const ContactPoint& contact);
};

namespace std {
    template<>
    struct hash<ContactManifold> {
        std::size_t operator()(const ContactManifold& cm) const {
            return cm.hash();
        }
    };
}