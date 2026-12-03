//
//  multiensemble.h
//
//  Jean Goulet
//  Copyleft 2017 UdeS
//
//  Modifie par : Vincent Ducharme, Automne 2022
//  Modifie par : MFAF, Automne 2025
//  Modifie par : MFAF, Automne 2026
//

#ifndef multiensembleImpl
#define multiensembleImpl

#include <algorithm>
#include <vector>
#include <list>
#include <sstream>
#include <ostream>
#include <utility>

using std::vector;
using std::list;
template <typename TYPE>
using classe_de_dispersion = std::hash<TYPE>;


template <typename TYPE>
class multiensemble
{
private:

    classe_de_dispersion<TYPE> disperseur;
    
    double m_facteur_min, m_facteur_max;
    size_t m_taille;
    vector<list<TYPE>*> m_rep;

    void ligne(std::ostream&, std::stringstream& s) const;
public:
    class iterator;
    multiensemble(size_t = 1);  //nombre minimal d'alveoles utiles
    ~multiensemble();
    multiensemble(const multiensemble&);
    
    multiensemble& operator=(const multiensemble&);

    void echange(multiensemble&);
    void reHache(size_t);

    iterator ajoute(const TYPE&);
    size_t retire(const TYPE&);
    iterator supprime(iterator);

    size_t nbInstances(const TYPE&) const;

    size_t taille() const { return m_taille; }
    bool estVide() const { return taille() == 0; }

    iterator begin();
    iterator end();

    //mise au point
    friend std::ostream& operator<<(std::ostream& out, const multiensemble& ums)
    {
        size_t largeur = 60;
        size_t i;
        size_t nba = ums.m_rep.size() - 1;
        std::string s1;
        if (ums.taille() > 1)
            s1 = "s";
        std::string s2;
        if (nba > 1)
            s2 = "s";
        std::stringstream outS;
        out << " " << std::string(largeur - 1, '-') << "\n";
        outS << ums.taille() << " element" << s1;
        ums.ligne(out, outS);
        outS << nba << " alveole" << s2;
        ums.ligne(out, outS);
        for (i = 0; i < nba; ++i)
        {
            outS << "[" << i << "] ";
            if (ums.m_rep[i] != nullptr)
                for (auto x : *ums.m_rep[i])
                    outS << x << " ";
            ums.ligne(out, outS);
        }
        outS << "[" << i << "]" << " fin";
        ums.ligne(out, outS);
        out << " " << std::string(largeur - 1, '-') << std::endl;
        return out;
    }
};

template <typename TYPE>
class multiensemble<TYPE>::iterator
{
    friend class multiensemble<TYPE>;
private:
    typename vector<list<TYPE>*>::iterator m_alv;
    typename list<TYPE>::iterator m_case;
    
    void avancer(); // méthode privée à coder dans le fichier à remettre
    void reculer(); // méthode privée à coder dans le fichier à remettre
    
    iterator() { }
    
    iterator(typename vector<list<TYPE>*>::iterator e_alv, typename list<TYPE>::iterator e_case)
    {
        m_alv = e_alv;
        m_case = e_case;
    }
    
public:
    const TYPE& operator*() const
    {
        return *m_case;
    }
    iterator& operator++()
    {
        avancer();
        return *this;
    }
    iterator operator++(int)
    {
        iterator copie(*this);
        avancer();
        return copie;
    }
    iterator& operator--()
    {
        reculer();
        return *this;
    }
    iterator operator--(int)
    {
        iterator copie(*this);
        reculer(); return
        copie;
    }
    bool operator==(const iterator& dr) const
    {
        if (m_alv != dr.m_alv)
            return false;
        return m_case == dr.m_case;
    }
    
    bool operator!=(const iterator& dr) const
    {
        return !(*this == dr);
    }
};

/////////////////////////////////////////////////////////////////////
// fonctions de base (constructeur, copieur, destructeur)

template <typename TYPE>
multiensemble<TYPE>::multiensemble(size_t alvmin) :
    m_facteur_max(2.0),
    m_facteur_min(0.75),
    m_taille(0)
{
    size_t nbalv = 1;
    while (nbalv <= alvmin)
        //nbalv += nbalv;
        nbalv*=2;

    //nbalv est la puissance de 2 superieure a alvmin
    for (size_t i = 0;i < nbalv; ++i)
        m_rep.push_back(nullptr);
    
    m_rep.back() = new list<TYPE>();
}

template <typename TYPE>
multiensemble<TYPE>::~multiensemble()
{
    for (auto& p : m_rep)
        delete p;
}

template <typename TYPE>
multiensemble<TYPE>::multiensemble(const multiensemble& source): m_facteur_max(source.m_facteur_max),
    m_facteur_min(source.m_facteur_min),
    m_taille(source.m_taille)
{
    m_rep.resize(source.m_rep.size());
    for (size_t i = 0;i < m_rep.size();++i)
        if (source.m_rep[i] == nullptr)
            m_rep[i] = nullptr;
        else
            m_rep[i] = new list<TYPE>(*source.m_rep[i]);
}

template <typename TYPE>
multiensemble<TYPE>& multiensemble<TYPE>::operator=(const multiensemble& source)
{
    if (this != &source)
    {
        multiensemble<TYPE> copie(source);
        echange(copie);
    }
    return *this;
}

/////////////////////////////////////////////////////////////////////
// swap
template <typename TYPE>
void multiensemble<TYPE>::echange(multiensemble& deux)
{
    std::swap(m_facteur_min, deux.m_facteur_min);
    std::swap(m_facteur_max, deux.m_facteur_max);
    std::swap(m_taille, deux.m_taille);
    std::swap(m_rep, deux.m_rep);
}

/////////////////////////////////////////////////////////////////////
// rehachage : refait la distribution des contenus car le vecteur change de taille

template <typename TYPE>
void multiensemble<TYPE>::reHache(size_t e_nvTaille)
{
    multiensemble<TYPE> copie(e_nvTaille);
    
    for (auto& contenu : *this)
        copie.ajoute(contenu);
    
    echange(copie);
}


/////////////////////////////////////////////////////////////////////
// Compte le nb d'instances du contenu

template <typename TYPE>
size_t multiensemble<TYPE>::nbInstances(const TYPE& e_contenu) const
{
    size_t noAlv = disperseur(e_contenu) % (m_rep.size() - 1);
    
    if (m_rep[noAlv] == nullptr)
        return 0;
    
    return std::count(m_rep[noAlv]->begin(), m_rep[noAlv]->end(), e_contenu);
}

/////////////////////////////////////////////////////////////////////
// iteration

template <typename TYPE>
typename multiensemble<TYPE>::iterator
multiensemble<TYPE>::begin()
{
    auto i = m_rep.begin();
    while (*i == nullptr)
        ++i;
    return iterator(i, (*i)->begin());
}

template <typename TYPE>
typename multiensemble<TYPE>::iterator multiensemble<TYPE>::end()
{
    return iterator(--m_rep.end(), m_rep.back()->begin());

}

/////////////////////////////////////////////////////////////////////
// mise au point

template <typename TYPE>
void multiensemble<TYPE>::ligne(std::ostream& out, std::stringstream& outS)const
{
    size_t largeur = 60;
    std::string s1 = std::string("| ") + outS.str();
    s1 += std::string(largeur, ' ');
    s1 = s1.substr(0, largeur) + "|";
    outS.str(" ");
    outS.clear();
    out << s1 << std::endl;
}

#include "multiensembleImpl.h"

#endif // !multiensembleImpl
