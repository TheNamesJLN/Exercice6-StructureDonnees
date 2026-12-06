// test_multiensemble.cpp
// Tests pour la classe multiensemble (adressage disperse).
//
// Compilation (multiensemble.h et multiensembleImpl.h dans le meme dossier) :
//     g++ -std=c++17 -Wall -Wextra -g test_multiensemble.cpp -o test_multiensemble
//     ./test_multiensemble
//
// Pour detecter les fuites et les acces invalides :
//     g++ -std=c++17 -g -fsanitize=address,undefined test_multiensemble.cpp -o test_multiensemble

#include <iostream>
#include <vector>
#include <string>
#include <set>
#include <algorithm>
#include <random>
#include <numeric>
#include "multiensemble.h"

using std::cout;
using std::string;
using std::vector;

// ---------------------------------------------------------------
// Mini cadre de tests
// ---------------------------------------------------------------
static int g_verifs = 0;
static int g_echecs = 0;
static int g_testsEchoues = 0;
static int g_tests = 0;
static const char* g_nomTest = "";

#define CHECK(cond)                                                          \
    do {                                                                     \
        ++g_verifs;                                                          \
        if (!(cond)) {                                                       \
            ++g_echecs;                                                      \
            cout << "  [ECHEC] " << g_nomTest << " ligne " << __LINE__       \
                 << " : " #cond "\n";                                        \
        }                                                                    \
    } while (0)

#define CHECK_EQ(a, b)                                                       \
    do {                                                                     \
        ++g_verifs;                                                          \
        auto va = (a);                                                       \
        auto vb = (b);                                                       \
        if (!(va == vb)) {                                                   \
            ++g_echecs;                                                      \
            cout << "  [ECHEC] " << g_nomTest << " ligne " << __LINE__       \
                 << " : " #a " == " #b "  (obtenu " << va << ", attendu "    \
                 << vb << ")\n";                                             \
        }                                                                    \
    } while (0)

#define RUN(fonction)                                                        \
    do {                                                                     \
        g_nomTest = #fonction;                                               \
        int avant = g_echecs;                                                \
        ++g_tests;                                                           \
        fonction();                                                          \
        if (g_echecs != avant) ++g_testsEchoues;                             \
        cout << (g_echecs == avant ? "[OK]    " : "[ECHEC] ") << #fonction   \
             << "\n";                                                        \
    } while (0)

// ---------------------------------------------------------------
// Utilitaires
// ---------------------------------------------------------------
template <typename T>
vector<T> versVecteur(multiensemble<T>& ms)
{
    vector<T> v;
    for (auto it = ms.begin(); it != ms.end(); ++it)
        v.push_back(*it);
    return v;
}

// parcours a l'envers depuis end() jusqu'a begin()
template <typename T>
vector<T> versVecteurInverse(multiensemble<T>& ms)
{
    vector<T> v;
    auto it = ms.end();
    while (it != ms.begin())
    {
        --it;
        v.push_back(*it);
    }
    return v;
}

template <typename T>
vector<T> trie(vector<T> v)
{
    std::sort(v.begin(), v.end());
    return v;
}

// nombre d'alveoles utiles, deduit de operator<<
template <typename T>
size_t nbAlveoles(const multiensemble<T>& ms)
{
    std::stringstream ss;
    ss << ms;
    string s = ss.str();
    size_t pos = s.find(" alveole");
    if (pos == string::npos) return 0;
    size_t debut = s.rfind('|', pos);
    return std::stoul(s.substr(debut + 1, pos - debut - 1));
}

// ---------------------------------------------------------------
// Construction
// ---------------------------------------------------------------
void test_construction_vide()
{
    multiensemble<int> ms;
    CHECK_EQ(ms.taille(), (size_t)0);
    CHECK(ms.estVide());
    CHECK(ms.begin() == ms.end());
    CHECK_EQ(ms.nbInstances(42), (size_t)0);
    CHECK_EQ(nbAlveoles(ms), (size_t)1);
}

void test_construction_alveoles_min()
{
    multiensemble<int> a(1);   // 2 cases -> 1 alveole
    multiensemble<int> b(2);   // 4 cases -> 3 alveoles
    multiensemble<int> c(10);  // 16 cases -> 15 alveoles
    CHECK_EQ(nbAlveoles(a), (size_t)1);
    CHECK_EQ(nbAlveoles(b), (size_t)3);
    CHECK_EQ(nbAlveoles(c), (size_t)15);
    CHECK(c.begin() == c.end());
}

// ---------------------------------------------------------------
// ajoute
// ---------------------------------------------------------------
void test_ajoute_un_element()
{
    multiensemble<int> ms;
    auto it = ms.ajoute(7);
    CHECK_EQ(*it, 7);
    CHECK_EQ(ms.taille(), (size_t)1);
    CHECK(!ms.estVide());
    CHECK_EQ(ms.nbInstances(7), (size_t)1);
    CHECK_EQ(ms.nbInstances(8), (size_t)0);
    CHECK(ms.begin() == it);
    auto suivant = it;
    ++suivant;
    CHECK(suivant == ms.end());
}

void test_ajoute_doublons()
{
    multiensemble<int> ms;
    ms.ajoute(5);
    ms.ajoute(5);
    ms.ajoute(5);
    ms.ajoute(6);
    CHECK_EQ(ms.taille(), (size_t)4);
    CHECK_EQ(ms.nbInstances(5), (size_t)3);
    CHECK_EQ(ms.nbInstances(6), (size_t)1);
    CHECK((trie(versVecteur(ms)) == vector<int>{5, 5, 5, 6}));
}

void test_ajoute_retourne_iterateur_valide()
{
    multiensemble<int> ms;
    for (int i = 0; i < 200; ++i)
    {
        auto it = ms.ajoute(i);
        CHECK_EQ(*it, i);   // l'iterateur retourne pointe sur l'element ajoute
    }
}

void test_ajoute_declenche_rehachage()
{
    multiensemble<int> ms;
    size_t avant = nbAlveoles(ms);
    for (int i = 0; i < 500; ++i)
        ms.ajoute(i);
    size_t apres = nbAlveoles(ms);
    CHECK(apres > avant);
    // le nombre d'alveoles doit etre de la forme 2^n - 1
    CHECK(((apres + 1) & apres) == 0);
    // facteur de charge max (2.0) respecte
    CHECK(static_cast<double>(ms.taille()) / apres <= 2.0);
    CHECK_EQ(ms.taille(), (size_t)500);
    for (int i = 0; i < 500; ++i)
        CHECK_EQ(ms.nbInstances(i), (size_t)1);
}

void test_ajoute_beaucoup_de_doublons()
{
    multiensemble<int> ms;
    for (int i = 0; i < 300; ++i)
        ms.ajoute(i % 3);
    CHECK_EQ(ms.taille(), (size_t)300);
    CHECK_EQ(ms.nbInstances(0), (size_t)100);
    CHECK_EQ(ms.nbInstances(1), (size_t)100);
    CHECK_EQ(ms.nbInstances(2), (size_t)100);
}

// ---------------------------------------------------------------
// iteration : avancer / reculer
// ---------------------------------------------------------------
void test_iteration_avant_compte_et_contenu()
{
    multiensemble<int> ms;
    vector<int> attendu;
    for (int i = 0; i < 100; ++i)
    {
        ms.ajoute(i * 3);
        attendu.push_back(i * 3);
    }
    size_t n = 0;
    for (auto it = ms.begin(); it != ms.end(); ++it)
        ++n;
    CHECK_EQ(n, (size_t)100);
    CHECK((trie(versVecteur(ms)) == attendu));
}

void test_iteration_arriere_visite_tout()
{
    multiensemble<int> ms;
    vector<int> attendu;
    for (int i = 0; i < 100; ++i)
    {
        ms.ajoute(i);
        //printf("%d a ete ajoute avec succes\n", i);
        attendu.push_back(i);
    }
    auto v = versVecteurInverse(ms);
    CHECK_EQ(v.size(), (size_t)100);   // detecte le saut du begin() de chaque alveole
    CHECK((trie(v) == attendu));
}

void test_iteration_arriere_est_inverse_de_avant()
{
    multiensemble<int> ms;
    for (int i = 0; i < 60; ++i)
        ms.ajoute(i * 7 % 23);
    auto avant = versVecteur(ms);
    auto arriere = versVecteurInverse(ms);
    std::reverse(arriere.begin(), arriere.end());
    CHECK((avant == arriere));
}

void test_iteration_postfixe_et_prefixe()
{
    multiensemble<int> ms;
    for (int i = 0; i < 10; ++i)
        ms.ajoute(i);

    auto it = ms.begin();
    int premier = *it;
    auto ancien = it++;
    CHECK_EQ(*ancien, premier);
    CHECK(it != ms.begin());

    auto it2 = it--;           // it2 = ancienne valeur, it recule
    CHECK(it == ms.begin());
    CHECK(it2 != it);

    ++it;
    --it;
    CHECK(it == ms.begin());
}

void test_iteration_aller_retour()
{
    multiensemble<int> ms;
    for (int i = 0; i < 40; ++i)
        ms.ajoute(i);

    // pour chaque position, ++ puis -- ramene au meme endroit
    for (auto it = ms.begin(); it != ms.end(); ++it)
    {
        auto copie = it;
        ++copie;
        --copie;
        CHECK(copie == it);
    }
}

void test_iteration_alveoles_nulles_au_milieu()
{
    // beaucoup d'alveoles, peu d'elements : plusieurs alveoles nulles consecutives
    multiensemble<int> ms(200);
    ms.ajoute(1);
    ms.ajoute(1000);
    ms.ajoute(100000);
    CHECK_EQ(versVecteur(ms).size(), (size_t)3);
    CHECK_EQ(versVecteurInverse(ms).size(), (size_t)3);
}

// ---------------------------------------------------------------
// retire
// ---------------------------------------------------------------
void test_retire_absent()
{
    multiensemble<int> ms;
    ms.ajoute(1);
    ms.ajoute(2);
    CHECK_EQ(ms.retire(99), (size_t)0);
    CHECK_EQ(ms.taille(), (size_t)2);
}

void test_retire_dans_vide()
{
    multiensemble<int> ms;
    CHECK_EQ(ms.retire(5), (size_t)0);
    CHECK_EQ(ms.taille(), (size_t)0);
    CHECK(ms.begin() == ms.end());
}

void test_retire_une_instance()
{
    multiensemble<int> ms;
    ms.ajoute(1);
    ms.ajoute(2);
    ms.ajoute(3);
    CHECK_EQ(ms.retire(2), (size_t)1);
    CHECK_EQ(ms.taille(), (size_t)2);
    CHECK_EQ(ms.nbInstances(2), (size_t)0);
    CHECK((trie(versVecteur(ms)) == vector<int>{1, 3}));
}

void test_retire_toutes_les_instances()
{
    multiensemble<int> ms;
    for (int i = 0; i < 5; ++i) ms.ajoute(10);
    ms.ajoute(11);
    ms.ajoute(12);
    CHECK_EQ(ms.retire(10), (size_t)5);
    CHECK_EQ(ms.taille(), (size_t)2);
    CHECK_EQ(ms.nbInstances(10), (size_t)0);
    CHECK_EQ(ms.nbInstances(11), (size_t)1);
    CHECK_EQ(ms.nbInstances(12), (size_t)1);
    CHECK_EQ(ms.retire(10), (size_t)0);   // deuxieme retrait : rien
}

void test_retire_dernier_element()
{
    multiensemble<int> ms;
    ms.ajoute(42);
    CHECK_EQ(ms.retire(42), (size_t)1);
    CHECK(ms.estVide());
    CHECK(ms.begin() == ms.end());
    // on peut reutiliser le multiensemble ensuite
    ms.ajoute(43);
    CHECK_EQ(ms.taille(), (size_t)1);
    CHECK_EQ(*ms.begin(), 43);
}

void test_retire_vide_les_alveoles_pour_begin()
{
    // si une alveole devient vide, begin()/++ ne doivent pas tomber dessus
    multiensemble<int> ms(50);
    for (int i = 0; i < 20; ++i) ms.ajoute(i);
    for (int i = 0; i < 20; i += 2) ms.retire(i);
    auto v = trie(versVecteur(ms));
    CHECK_EQ(v.size(), (size_t)10);
    for (int x : v) CHECK(x % 2 == 1);
    CHECK_EQ(versVecteurInverse(ms).size(), (size_t)10);
}

void test_retire_reduit_le_tableau()
{
    multiensemble<int> ms;
    for (int i = 0; i < 1000; ++i) ms.ajoute(i);
    size_t grand = nbAlveoles(ms);
    CHECK(grand > 100);
    for (int i = 0; i < 990; ++i)
        CHECK_EQ(ms.retire(i), (size_t)1);
    size_t petit = nbAlveoles(ms);
    CHECK(petit < grand);
    CHECK(((petit + 1) & petit) == 0);   // toujours 2^n - 1
    CHECK_EQ(ms.taille(), (size_t)10);
    for (int i = 990; i < 1000; ++i)
        CHECK_EQ(ms.nbInstances(i), (size_t)1);
}

void test_retire_tout_puis_reajoute()
{
    multiensemble<int> ms;
    for (int i = 0; i < 300; ++i) ms.ajoute(i);
    for (int i = 0; i < 300; ++i) ms.retire(i);
    CHECK(ms.estVide());
    CHECK(ms.begin() == ms.end());
    CHECK(nbAlveoles(ms) >= 1);
    for (int i = 0; i < 50; ++i) ms.ajoute(i);
    CHECK_EQ(ms.taille(), (size_t)50);
}

void test_retire_avec_reference_dans_le_conteneur()
{
    // la valeur passee a retire est une reference vers un element du conteneur
    multiensemble<int> ms;
    for (int i = 0; i < 10; ++i) ms.ajoute(5);
    ms.ajoute(6);
    const int& ref = *ms.begin();
    int copie = ref;
    size_t attendu = (copie == 5) ? 10 : 1;
    CHECK_EQ(ms.retire(ref), attendu);
    CHECK_EQ(ms.nbInstances(copie), (size_t)0);
}

// ---------------------------------------------------------------
// supprime
// ---------------------------------------------------------------
void test_supprime_un_seul_element()
{
    multiensemble<int> ms;
    ms.ajoute(1);
    ms.ajoute(2);
    ms.ajoute(3);
    auto it = ms.begin();
    int val = *it;
    ms.supprime(it);
    CHECK_EQ(ms.taille(), (size_t)2);
    CHECK_EQ(ms.nbInstances(val), (size_t)0);
}

void test_supprime_une_seule_instance_parmi_doublons()
{
    multiensemble<int> ms;
    ms.ajoute(5);
    ms.ajoute(5);
    ms.ajoute(5);
    ms.supprime(ms.begin());
    CHECK_EQ(ms.taille(), (size_t)2);
    CHECK_EQ(ms.nbInstances(5), (size_t)2);
}

void test_supprime_retourne_le_suivant()
{
    multiensemble<int> ms;
    for (int i = 0; i < 30; ++i) ms.ajoute(i);

    auto it = ms.begin();
    ++it; ++it;
    auto attendu = it;
    ++attendu;
    int valAttendue = *attendu;

    auto res = ms.supprime(it);
    CHECK(res != ms.end());
    CHECK_EQ(*res, valAttendue);
}

void test_supprime_dernier_retourne_end()
{
    multiensemble<int> ms;
    for (int i = 0; i < 30; ++i) ms.ajoute(i);
    auto dernier = ms.end();
    --dernier;
    auto res = ms.supprime(dernier);
    CHECK(res == ms.end());
    CHECK_EQ(ms.taille(), (size_t)29);
}

void test_supprime_seul_element()
{
    multiensemble<int> ms;
    ms.ajoute(9);
    auto res = ms.supprime(ms.begin());
    CHECK(res == ms.end());
    CHECK(ms.estVide());
    CHECK(ms.begin() == ms.end());
}

void test_supprime_boucle_tout_effacer()
{
    multiensemble<int> ms;
    for (int i = 0; i < 200; ++i) ms.ajoute(i % 37);
    size_t compte = 0;
    auto it = ms.begin();
    while (it != ms.end())
    {
        it = ms.supprime(it);
        ++compte;
    }
    CHECK_EQ(compte, (size_t)200);
    CHECK(ms.estVide());
    CHECK(ms.begin() == ms.end());
}

void test_supprime_boucle_conditionnelle()
{
    // supprimer tous les pairs avec le patron classique
    multiensemble<int> ms;
    for (int i = 0; i < 100; ++i) ms.ajoute(i);
    auto it = ms.begin();
    while (it != ms.end())
    {
        if (*it % 2 == 0) it = ms.supprime(it);
        else ++it;
    }
    CHECK_EQ(ms.taille(), (size_t)50);
    for (int x : versVecteur(ms)) CHECK(x % 2 == 1);
    CHECK_EQ(versVecteurInverse(ms).size(), (size_t)50);
}

void test_supprime_vide_alveole_puis_iteration_arriere()
{
    multiensemble<int> ms(100);
    for (int i = 0; i < 30; ++i) ms.ajoute(i);
    auto it = ms.begin();
    while (it != ms.end() && ms.taille() > 5)
        it = ms.supprime(it);
    CHECK_EQ(versVecteur(ms).size(), ms.taille());
    CHECK_EQ(versVecteurInverse(ms).size(), ms.taille());
}

// ---------------------------------------------------------------
// copie, affectation, echange
// ---------------------------------------------------------------
void test_constructeur_copie()
{
    multiensemble<int> a;
    for (int i = 0; i < 100; ++i) a.ajoute(i);
    multiensemble<int> b(a);
    CHECK_EQ(b.taille(), a.taille());
    CHECK((trie(versVecteur(a)) == trie(versVecteur(b))));
    // independance
    b.retire(0);
    CHECK_EQ(a.nbInstances(0), (size_t)1);
    CHECK_EQ(b.nbInstances(0), (size_t)0);
    a.ajoute(1000);
    CHECK_EQ(b.nbInstances(1000), (size_t)0);
}

void test_affectation()
{
    multiensemble<int> a, b;
    for (int i = 0; i < 50; ++i) a.ajoute(i);
    for (int i = 100; i < 110; ++i) b.ajoute(i);
    b = a;
    CHECK_EQ(b.taille(), (size_t)50);
    CHECK((trie(versVecteur(a)) == trie(versVecteur(b))));
    b.retire(10);
    CHECK_EQ(a.nbInstances(10), (size_t)1);
}

void test_auto_affectation()
{
    multiensemble<int> a;
    for (int i = 0; i < 20; ++i) a.ajoute(i);
    auto& ref = a;
    a = ref;
    CHECK_EQ(a.taille(), (size_t)20);
    CHECK_EQ(versVecteur(a).size(), (size_t)20);
}

void test_echange()
{
    multiensemble<int> a, b;
    for (int i = 0; i < 10; ++i) a.ajoute(i);
    for (int i = 0; i < 300; ++i) b.ajoute(i + 1000);
    a.echange(b);
    CHECK_EQ(a.taille(), (size_t)300);
    CHECK_EQ(b.taille(), (size_t)10);
    CHECK_EQ(a.nbInstances(1000), (size_t)1);
    CHECK_EQ(b.nbInstances(3), (size_t)1);
}

// ---------------------------------------------------------------
// Autres types
// ---------------------------------------------------------------
void test_type_string()
{
    multiensemble<string> ms;
    ms.ajoute("allo");
    ms.ajoute("monde");
    ms.ajoute("allo");
    ms.ajoute("");
    CHECK_EQ(ms.taille(), (size_t)4);
    CHECK_EQ(ms.nbInstances("allo"), (size_t)2);
    CHECK_EQ(ms.nbInstances(""), (size_t)1);
    CHECK_EQ(ms.retire("allo"), (size_t)2);
    CHECK_EQ(ms.taille(), (size_t)2);
    CHECK((trie(versVecteur(ms)) == vector<string>{"", "monde"}));
}

void test_type_char()
{
    multiensemble<char> ms;
    string texte = "abracadabra";
    for (char c : texte) ms.ajoute(c);
    CHECK_EQ(ms.nbInstances('a'), (size_t)5);
    CHECK_EQ(ms.nbInstances('b'), (size_t)2);
    CHECK_EQ(ms.nbInstances('r'), (size_t)2);
    CHECK_EQ(ms.nbInstances('z'), (size_t)0);
}

// ---------------------------------------------------------------
// Comparaison avec std::multiset sur des operations aleatoires
// ---------------------------------------------------------------
void test_aleatoire_contre_multiset()
{
    std::mt19937 gen(12345);
    multiensemble<int> ms;
    std::multiset<int> ref;

    for (int tour = 0; tour < 20000; ++tour)
    {
        int op = gen() % 10;
        int val = gen() % 200;

        if (op < 6)                       // ajoute
        {
            ms.ajoute(val);
            ref.insert(val);
        }
        else if (op < 8)                  // retire
        {
            size_t attendu = ref.erase(val);
            CHECK_EQ(ms.retire(val), attendu);
        }
        else if (!ref.empty())            // supprime a une position quelconque
        {
            size_t pas = gen() % ms.taille();
            auto it = ms.begin();
            for (size_t k = 0; k < pas; ++k) ++it;
            int v = *it;
            ms.supprime(it);
            ref.erase(ref.find(v));
        }

        if (tour % 500 == 0)
        {
            CHECK_EQ(ms.taille(), ref.size());
            auto v = trie(versVecteur(ms));
            CHECK((v == vector<int>(ref.begin(), ref.end())));
            CHECK_EQ(versVecteurInverse(ms).size(), ref.size());
        }
    }

    CHECK_EQ(ms.taille(), ref.size());
    for (int v = 0; v < 200; ++v)
        CHECK_EQ(ms.nbInstances(v), ref.count(v));
}

void test_facteurs_de_charge_respectes()
{
    multiensemble<int> ms;
    for (int i = 0; i < 5000; ++i)
    {
        ms.ajoute(i);
        double charge = static_cast<double>(ms.taille()) / nbAlveoles(ms);
        if (charge > 2.0) { CHECK(charge <= 2.0); break; }
    }
}

// ---------------------------------------------------------------
int main()
{
    cout << "=== Tests multiensemble ===\n";

    RUN(test_construction_vide);
    RUN(test_construction_alveoles_min);

    RUN(test_ajoute_un_element);
    RUN(test_ajoute_doublons);
    RUN(test_ajoute_retourne_iterateur_valide);
    RUN(test_ajoute_declenche_rehachage);
    RUN(test_ajoute_beaucoup_de_doublons);

    RUN(test_iteration_avant_compte_et_contenu);
    RUN(test_iteration_arriere_visite_tout);
    RUN(test_iteration_arriere_est_inverse_de_avant);
    RUN(test_iteration_postfixe_et_prefixe);
    RUN(test_iteration_aller_retour);
    RUN(test_iteration_alveoles_nulles_au_milieu);

    RUN(test_retire_absent);
    RUN(test_retire_dans_vide);
    RUN(test_retire_une_instance);
    RUN(test_retire_toutes_les_instances);
    RUN(test_retire_dernier_element);
    RUN(test_retire_vide_les_alveoles_pour_begin);
    RUN(test_retire_reduit_le_tableau);
    RUN(test_retire_tout_puis_reajoute);
    RUN(test_retire_avec_reference_dans_le_conteneur);

    RUN(test_supprime_un_seul_element);
    RUN(test_supprime_une_seule_instance_parmi_doublons);
    RUN(test_supprime_retourne_le_suivant);
    RUN(test_supprime_dernier_retourne_end);
    RUN(test_supprime_seul_element);
    RUN(test_supprime_boucle_tout_effacer);
    RUN(test_supprime_boucle_conditionnelle);
    RUN(test_supprime_vide_alveole_puis_iteration_arriere);

    RUN(test_constructeur_copie);
    RUN(test_affectation);
    RUN(test_auto_affectation);
    RUN(test_echange);

    RUN(test_type_string);
    RUN(test_type_char);

    RUN(test_aleatoire_contre_multiset);
    RUN(test_facteurs_de_charge_respectes);

    cout << "\n" << g_tests - g_testsEchoues << "/" << g_tests
         << " tests reussis, " << g_verifs - g_echecs << "/" << g_verifs
         << " verifications reussies.\n";
    return g_echecs == 0 ? 0 : 1;
}
