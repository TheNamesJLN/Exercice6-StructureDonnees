//
//  unordered_setImpl.h
//  unordered_multiset
//
//  AUteur : Jean Goulet
//  Copyleft 2017
//
//  Modifie par : Vincent Ducharme, Automne 2022
//  Modifi par : Marie-Flavie Auclair-Fortier, Automne 2026
//
//  Devoir fait par
//     Coéquipier 1 :
//     Coéquipier 2 :

#ifndef multiensembleImpl_h
#define multiensembleImpl_h

#include <algorithm>

///////////////////////////////////////////
// avancer et reculer un iterateur

template <typename TYPE>
void multiensemble<TYPE>::iterator::avancer()
{

    // a completer

    m_case++;
    if (m_case==(*m_alv)->end()) {


            m_alv++;
            while (*m_alv==nullptr) {
                m_alv++;
            }

        m_case=(*m_alv)->begin();

    }


}

template <typename TYPE>
void multiensemble<TYPE>::iterator::reculer()
{

    // a completer
    if (m_case==(*m_alv)->begin()) {

        m_alv--;
        while (*m_alv==nullptr) {
            m_alv--;
        }

        m_case=(*m_alv)->end();

    }
    m_case--;
}

/////////////////////////////////////////////////////////////////////
// fonctions generatrices

template <typename TYPE>
typename multiensemble<TYPE>::iterator
multiensemble<TYPE>::ajoute(const TYPE& val)
{
     // code a remplacer
    double facteur= static_cast<double>(m_taille+1)/(m_rep.size()-1);

    //vérification du facteur
    if (facteur>m_facteur_max) {
            reHache(((m_rep.size()-1)*2));
    }

    size_t dispersion = disperseur(val) % (m_rep.size()-1);
    if (m_rep[dispersion]==nullptr) {
        m_rep[dispersion]=new list<TYPE>();
    }
    m_rep[dispersion]->push_back(val);
    m_taille++;

    auto p= m_rep[dispersion]->end();
    p--;
    auto it=m_rep.begin()+dispersion;
    return iterator(it,p);
}

template <typename TYPE>
size_t multiensemble<TYPE>::retire(const TYPE& val)
{
    // code a remplacer
    size_t noAlv = disperseur(val) % (m_rep.size()-1);
    if (m_rep[noAlv]==nullptr) {
        return 0;
    }

    size_t avant = m_rep[noAlv]->size();
    m_rep[noAlv]->remove(val);
    size_t nbRetires = avant - m_rep[noAlv]->size();

    if (m_rep[noAlv]->empty()) {
        delete m_rep[noAlv];
        m_rep[noAlv]=nullptr;
    }
    m_taille -= nbRetires;

    size_t nbAlv = m_rep.size() - 1;
    if (nbAlv > 1 && static_cast<double>(m_taille) / nbAlv < m_facteur_min) {
        // reste à voir si on doit cast le m_taille en double, penserais pas mais on verra avec les tests.
        reHache((nbAlv - 1) / 2);
        // fonctionne parce que le ctor prends la plus petite puissance de 2 supérieure à la valeur donnée
    }

    return nbRetires;
}

template <typename TYPE>
typename multiensemble<TYPE>::iterator
multiensemble<TYPE>::supprime(typename multiensemble<TYPE>::iterator e_iter)
{
    // pas plein de conviciton pour celle la en toute honnêteté, mais je crois que c'est correct. On va voir avec les tests.
    iterator suivant(e_iter);
    ++suivant;

    (*e_iter.m_alv)->erase(e_iter.m_case);
    if ((*e_iter.m_alv)->empty()) {
        delete *e_iter.m_alv;
        *e_iter.m_alv = nullptr;
    }
    m_taille--;

     return suivant;
}

#endif // !multiensembleImpl_h

